#pragma once

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "WallpaperEngine/Application/ApplicationContext.h"
#include "WallpaperEngine/Testing/Cases/TestSupport.h"

namespace PlasmaTest {
namespace fs = std::filesystem;
using namespace std::chrono_literals;
using WallpaperEngine::Application::ApplicationContext;
using WallpaperEngine::Testing::readFile;
using WallpaperEngine::Testing::writeFile;

constexpr const char* DEFAULT_OPTIONS = "fill false 0 /lwe/assets 100 true false";

struct Environment {
    explicit Environment (const fs::path& root) {
	set ("XDG_RUNTIME_DIR", root / "run");
	set ("XDG_CACHE_HOME", root / "cache");
	set ("XDG_CONFIG_HOME", root / "config");
	set ("LWE_STEAM_DIR", root / "Program Files (x86)" / "Steam");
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

    void set (const std::string& name, const fs::path& value) {
	const char* previous = getenv (name.c_str ());

	saved.emplace_back (name, previous == nullptr ? "" : previous);
	setenv (name.c_str (), value.c_str (), 1);
    }

    std::vector<std::pair<std::string, std::string>> saved;
};

struct Helper : WallpaperEngine::Testing::TempDir {
    explicit Helper (bool windowsSteam = false) : TempDir ("lwe-plasma-helper"), environment (root) {
	fs::create_directories (root / "run");
	fs::create_directories (root / "bin");

	if (windowsSteam) {
	    fs::create_directories (
		root / "Program Files (x86)" / "Steam" / "steamapps" / "common" / "wallpaper_engine" / "assets"
	    );
	}

	fs::copy_file (LWE_PLASMA_HELPER, script ());
	fs::permissions (script (), fs::perms::owner_all);

	writeFile (
	    root / "bin" / "linux-wallpaperengine",
	    "#!/bin/sh\nprintf '%s\\n' \"$@\" >\"" + (root / "arguments.tmp").string () + "\"\nmv \"" + (root / "arguments.tmp").string ()
		+ "\" \"" + (root / "arguments").string () + "\"\nif [ -e \"" + (root / "stay").string ()
		+ "\" ]; then\n    trap 'echo usr1 >>\"" + (root / "signals").string ()
		+ "\"' USR1\n    while :; do sleep 0.1; done\nfi\n"
	);
	fs::permissions (root / "bin" / "linux-wallpaperengine", fs::perms::owner_all);
	writeFile (root / "media" / "clip.mp4", "video");
    }

    ~Helper () { std::system (("'" + script ().string () + "' stop eDP-1").c_str ()); }

    [[nodiscard]] fs::path script () const { return root / "bin" / "linux-wallpaperengine-plasma"; }

    [[nodiscard]] fs::path state (const std::string& name) const {
	return root / "run" / "linux-wallpaperengine-plasma" / ("eDP-1." + name);
    }

    void keepRunning () const { writeFile (root / "stay", ""); }

    void writeAppletsrc (const std::string& plugin, const std::string& image, const std::string& extra = "") const {
	writeFile (
	    root / "config" / "plasma-org.kde.plasma.desktop-appletsrc",
	    "[Containments][1]\nwallpaperplugin=org.kde.image\n\n[Containments][1][Wallpaper][org.kde.image][General]\n"
	    "Image=file:///elsewhere/other.png\nFillMode=1\n\n[Containments][2]\nwallpaperplugin="
		+ plugin + "\n\n[Containments][2][Wallpaper][org.kde.image][General]\nImage=file://" + image + "\n" + extra
	);
    }

    [[nodiscard]] std::vector<std::string> backgroundLines () const {
	std::vector<std::string> result;
	std::istringstream lines (readFile (state ("background")));

	for (std::string line; std::getline (lines, line);) {
	    result.push_back (line);
	}

	return result;
    }

    void execute (const std::string& arguments) const {
	REQUIRE (std::system (("'" + script ().string () + "' " + arguments).c_str ()) == 0);
    }

    void play (const std::string& options = DEFAULT_OPTIONS) const {
	fs::remove (root / "arguments");
	execute ("start eDP-1 '" + (root / "media" / "clip.mp4").string () + "' " + options);

	for (int attempt = 0; attempt < 100 && !fs::exists (root / "arguments"); ++attempt) {
	    std::this_thread::sleep_for (50ms);
	}

	REQUIRE (fs::exists (root / "arguments"));
    }

    void adjust (const std::string& options) const {
	fs::remove (root / "arguments");
	execute ("start eDP-1 '" + (root / "media" / "clip.mp4").string () + "' " + options);
    }

    [[nodiscard]] bool engineRuns () const {
	if (!fs::exists (state ("pid"))) {
	    return false;
	}

	std::string pid = readFile (state ("pid"));

	while (!pid.empty () && std::isspace (static_cast<unsigned char> (pid.back ()))) {
	    pid.pop_back ();
	}

	return fs::exists ("/proc/" + pid);
    }

    [[nodiscard]] std::string signals () const {
	for (int attempt = 0; attempt < 100 && !fs::exists (root / "signals"); ++attempt) {
	    std::this_thread::sleep_for (50ms);
	}

	return fs::exists (root / "signals") ? readFile (root / "signals") : std::string ();
    }

    [[nodiscard]] fs::path backgroundProject () const {
	const auto content = readFile (state ("background"));

	return fs::path (content.substr (0, content.find ('\n')));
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

inline std::string valueOf (const std::vector<std::string>& arguments, const std::string& flag) {
    for (size_t index = 0; index + 1 < arguments.size (); ++index) {
	if (arguments[index] == flag) {
	    return arguments[index + 1];
	}
    }

    return {};
}

inline bool has (const std::vector<std::string>& arguments, const std::string& flag) {
    return std::find (arguments.begin (), arguments.end (), flag) != arguments.end ();
}
}
