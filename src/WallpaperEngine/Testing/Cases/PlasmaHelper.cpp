#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "TestSupport.h"
#include "WallpaperEngine/Application/ApplicationContext.h"

using Catch::Approx;
using WallpaperEngine::Application::ApplicationContext;
using WallpaperEngine::Testing::readFile;
using WallpaperEngine::Testing::writeFile;
namespace fs = std::filesystem;
using namespace std::chrono_literals;

namespace {
struct Environment {
    Environment (const fs::path& runtime, const fs::path& cache, const fs::path& steam) {
	remember ("XDG_RUNTIME_DIR");
	remember ("XDG_CACHE_HOME");
	remember ("LWE_STEAM_DIR");
	setenv ("XDG_RUNTIME_DIR", runtime.c_str (), 1);
	setenv ("XDG_CACHE_HOME", cache.c_str (), 1);
	setenv ("LWE_STEAM_DIR", steam.c_str (), 1);
    }

    ~Environment () {
	for (const auto& [name, value] : saved) {
	    if (value.empty ()) {
		unsetenv (name.c_str ());
	    } else {
		setenv (name.c_str (), value.c_str (), 1);
	    }
	}
    }

    Environment (const Environment&) = delete;
    Environment& operator= (const Environment&) = delete;

    void remember (const std::string& name) {
	const char* value = getenv (name.c_str ());

	saved.emplace_back (name, value == nullptr ? "" : value);
    }

    std::vector<std::pair<std::string, std::string>> saved;
};

struct Helper : WallpaperEngine::Testing::TempDir {
    explicit Helper (bool windowsSteam = false) :
	TempDir ("lwe-plasma-helper"),
	environment (root / "run", root / "cache", root / "Program Files (x86)" / "Steam") {
	fs::create_directories (root / "run");

	if (windowsSteam) {
	    fs::create_directories (
		root / "Program Files (x86)" / "Steam" / "steamapps" / "common" / "wallpaper_engine" / "assets"
	    );
	}

	fs::create_directories (root / "bin");
	fs::copy_file (LWE_PLASMA_HELPER, root / "bin" / "linux-wallpaperengine-plasma");
	fs::permissions (root / "bin" / "linux-wallpaperengine-plasma", fs::perms::owner_all);

	writeFile (
	    root / "bin" / "linux-wallpaperengine",
	    "#!/bin/sh\nprintf '%s\\n' \"$@\" >\"" + (root / "arguments.tmp").string () + "\"\nmv \"" + (root / "arguments.tmp").string ()
		+ "\" \"" + (root / "arguments").string () + "\"\nif [ -e \"" + (root / "stay").string ()
		+ "\" ]; then\n    trap 'echo usr1 >>\"" + (root / "signals").string ()
		+ "\"' USR1\n    while :; do sleep 0.1; done\nfi\n"
	);
	fs::permissions (root / "bin" / "linux-wallpaperengine", fs::perms::owner_all);
    }

    ~Helper () {
	const auto command = "'" + (root / "bin" / "linux-wallpaperengine-plasma").string () + "' stop eDP-1";

	std::system (command.c_str ());
    }

    void keepRunning () const { writeFile (root / "stay", ""); }

    [[nodiscard]] bool restarted () const { return fs::exists (root / "arguments"); }

    [[nodiscard]] std::string signals () const {
	for (int attempt = 0; attempt < 100 && !fs::exists (root / "signals"); ++attempt) {
	    std::this_thread::sleep_for (50ms);
	}

	return fs::exists (root / "signals") ? readFile (root / "signals") : std::string ();
    }

    [[nodiscard]] std::string control () const {
	return readFile (root / "run" / "linux-wallpaperengine-plasma" / "eDP-1.control");
    }

    void run (const std::string& arguments) const {
	fs::remove (root / "arguments");

	const auto command = "'" + (root / "bin" / "linux-wallpaperengine-plasma").string () + "' " + arguments;

	REQUIRE (std::system (command.c_str ()) == 0);

	for (int attempt = 0; attempt < 100 && !fs::exists (root / "arguments"); ++attempt) {
	    std::this_thread::sleep_for (50ms);
	}

	REQUIRE (fs::exists (root / "arguments"));
    }

    void adjust (const std::string& arguments) const {
	fs::remove (root / "arguments");

	const auto command = "'" + (root / "bin" / "linux-wallpaperengine-plasma").string () + "' " + arguments;

	REQUIRE (std::system (command.c_str ()) == 0);
    }

    [[nodiscard]] std::vector<std::string> engineArguments () const {
	std::vector<std::string> result;
	std::istringstream lines (readFile (root / "arguments"));

	for (std::string line; std::getline (lines, line);) {
	    result.push_back (line);
	}

	return result;
    }

    Environment environment;
};

struct Parsed {
    explicit Parsed (const std::vector<std::string>& arguments) : storage { "linux-wallpaperengine" } {
	storage.insert (storage.end (), arguments.begin (), arguments.end ());

	for (auto& argument : storage) {
	    argv.push_back (argument.data ());
	}

	context = std::make_unique<ApplicationContext> (static_cast<int> (argv.size ()), argv.data ());
	context->loadSettingsFromArgv ();
    }

    [[nodiscard]] double mpvVolume () const {
	const auto& audio = context->settings.audio;

	return audio.enabled ? audio.volume * 100.0 / 128.0 : 0.0;
    }

    std::vector<std::string> storage;
    std::vector<char*> argv;
    std::unique_ptr<ApplicationContext> context;
};

std::string value (const std::vector<std::string>& arguments, const std::string& flag) {
    for (size_t index = 0; index + 1 < arguments.size (); ++index) {
	if (arguments[index] == flag) {
	    return arguments[index + 1];
	}
    }

    return {};
}
}

TEST_CASE ("the Plasma helper starts a video at the full volume the plugin asks for", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "media" / "clip with space.mp4", "video");
    helper.run ("start eDP-1 '" + (helper.root / "media" / "clip with space.mp4").string () + "' fill false 0 /lwe/assets 100");

    const auto arguments = helper.engineArguments ();
    const Parsed parsed (arguments);

    CHECK (value (arguments, "--screen-root") == "eDP-1");
    CHECK (parsed.context->settings.audio.enabled);
    CHECK (parsed.mpvVolume () == Approx (100.0));
}

TEST_CASE ("the Plasma helper scales the volume of the plugin to the engine's range", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "media" / "clip.mp4", "video");
    helper.run ("start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill false 0 /lwe/assets 50");

    CHECK (Parsed (helper.engineArguments ()).mpvVolume () == Approx (50.0).margin (1.0));
}

TEST_CASE ("the Plasma helper mutes the wallpaper only when asked to", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "media" / "clip.mp4", "video");
    helper.run ("start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill true 0 /lwe/assets 100");

    const Parsed parsed (helper.engineArguments ());

    CHECK (parsed.context->settings.audio.enabled);
    CHECK (parsed.mpvVolume () == Approx (0.0));
}

TEST_CASE ("the Plasma helper changes the volume and the mute of a running engine without restarting it", "[plasma]") {
    const Helper helper;

    helper.keepRunning ();
    writeFile (helper.root / "media" / "clip.mp4", "video");

    const auto start = "start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill ";

    helper.run (start + "false 0 /lwe/assets 100 true false");

    const auto pid = readFile (helper.root / "run" / "linux-wallpaperengine-plasma" / "eDP-1.pid");

    helper.adjust (start + "true 0 /lwe/assets 100 true false");

    CHECK_FALSE (helper.restarted ());
    CHECK (helper.signals () == "usr1\n");
    CHECK (helper.control () == "volume=0\n");
    CHECK (readFile (helper.root / "run" / "linux-wallpaperengine-plasma" / "eDP-1.pid") == pid);
}

TEST_CASE ("the Plasma helper restarts the engine when a setting that cannot change live changes", "[plasma]") {
    const Helper helper;

    helper.keepRunning ();
    writeFile (helper.root / "media" / "clip.mp4", "video");

    const auto start = "start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill ";

    helper.run (start + "false 0 /lwe/assets 100 true false");
    helper.run (start + "false 0 /lwe/assets 100 false false");

    CHECK_FALSE (Parsed (helper.engineArguments ()).context->settings.audio.fade.enabled);
}

TEST_CASE ("the Plasma helper turns the loop crossfade on only when the plugin asks for it", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "media" / "clip.mp4", "video");

    const auto start = "start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill false 0 /lwe/assets 100 true ";

    helper.run (start + "true");
    CHECK (Parsed (helper.engineArguments ()).context->settings.audio.loopCrossfade.enabled);

    helper.run (start + "false");
    CHECK_FALSE (Parsed (helper.engineArguments ()).context->settings.audio.loopCrossfade.enabled);
}

TEST_CASE ("the Plasma helper gives a single video a project folder the engine can read it from", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "media" / "clip.mp4", "video");
    helper.run ("start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill false 0 /lwe/assets 100");

    const fs::path folder = value (helper.engineArguments (), "--bg");

    REQUIRE (fs::exists (folder / "project.json"));
    CHECK_FALSE (fs::is_symlink (folder / "clip.mp4"));
    CHECK (fs::is_regular_file (folder / "clip.mp4"));
    CHECK (readFile (folder / "clip.mp4") == "video");
}

TEST_CASE ("the Plasma helper finds the assets in a Steam on a mounted Windows partition", "[plasma]") {
    const Helper helper (true);

    writeFile (helper.root / "media" / "clip.mp4", "video");
    helper.run ("start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill false 0 '' 100");

    CHECK (
	value (helper.engineArguments (), "--assets-dir")
	== (helper.root / "Program Files (x86)" / "Steam" / "steamapps" / "common" / "wallpaper_engine" / "assets").string ()
    );
}

TEST_CASE ("the Plasma helper leaves the assets to the engine when it finds none", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "media" / "clip.mp4", "video");
    helper.run ("start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill false 0 '' 100");

    const auto arguments = helper.engineArguments ();

    CHECK (std::find (arguments.begin (), arguments.end (), "--assets-dir") == arguments.end ());
}

TEST_CASE ("the Plasma helper takes the preview of a project folder as its thumbnail", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "project" / "preview.jpg", "jpeg");

    const auto command = "'" + (helper.root / "bin" / "linux-wallpaperengine-plasma").string () + "' thumbnail '"
			 + (helper.root / "project").string () + "' >'" + (helper.root / "thumbnail").string () + "'";

    REQUIRE (std::system (command.c_str ()) == 0);
    CHECK (readFile (helper.root / "thumbnail") == (helper.root / "project" / "preview.jpg").string ());
}

TEST_CASE ("the Plasma helper turns the fade effect on when the plugin asks for it", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "media" / "clip.mp4", "video");
    helper.run ("start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill false 0 /lwe/assets 100 true");

    const auto arguments = helper.engineArguments ();

    CHECK (std::ranges::find (arguments, "--audio-fade") != arguments.end ());
    CHECK (Parsed (arguments).context->settings.audio.fade.enabled);
}

TEST_CASE ("the Plasma helper turns the fade effect off when the plugin asks for it", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "media" / "clip.mp4", "video");
    helper.run ("start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill false 0 /lwe/assets 100 false");

    const auto arguments = helper.engineArguments ();

    CHECK (std::ranges::find (arguments, "--no-audio-fade") != arguments.end ());
    CHECK_FALSE (Parsed (arguments).context->settings.audio.fade.enabled);
}

TEST_CASE ("the Plasma helper hands the assets folder to the engine", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "media" / "clip.mp4", "video");
    helper.run ("start eDP-1 '" + (helper.root / "media" / "clip.mp4").string () + "' fill false 0 '/lwe/assets folder' 100");

    CHECK (value (helper.engineArguments (), "--assets-dir") == "/lwe/assets folder");
}
