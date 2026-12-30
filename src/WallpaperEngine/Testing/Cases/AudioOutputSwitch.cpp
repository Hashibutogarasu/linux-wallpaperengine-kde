#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestSupport.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <memory>
#include <mpv/client.h>
#include <string>
#include <string_view>

namespace {
struct Scratch : WallpaperEngine::Testing::TempDir {
    Scratch () : TempDir ("lwe-audio-output-test") { }
};

struct PlayerDeleter {
    void operator() (mpv_handle* handle) const { mpv_terminate_destroy (handle); }
};

using Player = std::unique_ptr<mpv_handle, PlayerDeleter>;

Player startOnNullOutput (const std::filesystem::path& capture, double volume) {
    Player player (mpv_create ());

    REQUIRE (player != nullptr);

    for (const auto& [name, value] : {
	     std::pair<const char*, std::string> { "config", "no" },
	     { "vo", "null" },
	     { "audio-device", "null" },
	     { "audio-format", "float" },
	     { "ao-pcm-file", capture.string () },
	     { "ao-pcm-waveheader", "no" },
	     { "keep-open", "yes" },
	 }) {
	REQUIRE (mpv_set_option_string (player.get (), name, value.c_str ()) >= 0);
    }

    REQUIRE (mpv_initialize (player.get ()) >= 0);
    REQUIRE (mpv_set_property (player.get (), "volume", MPV_FORMAT_DOUBLE, &volume) >= 0);
    REQUIRE (mpv_observe_property (player.get (), 0, "current-ao", MPV_FORMAT_STRING) >= 0);
    REQUIRE (mpv_observe_property (player.get (), 0, "eof-reached", MPV_FORMAT_FLAG) >= 0);

    const char* command[] = { "loadfile", "av://lavfi:sine=frequency=440:duration=5", nullptr };

    REQUIRE (mpv_command (player.get (), command) >= 0);

    return player;
}

template <typename Matches> bool waitForProperty (mpv_handle* player, std::string_view name, Matches matches) {
    const auto deadline = std::chrono::steady_clock::now () + std::chrono::seconds (15);

    while (std::chrono::steady_clock::now () < deadline) {
	const mpv_event* event = mpv_wait_event (player, 0.1);

	if (event->event_id != MPV_EVENT_PROPERTY_CHANGE) {
	    continue;
	}

	const auto& property = *static_cast<const mpv_event_property*> (event->data);

	if (property.name == name && property.format != MPV_FORMAT_NONE && matches (property.data)) {
	    return true;
	}
    }

    return false;
}

bool waitForOutput (mpv_handle* player, std::string_view output) {
    return waitForProperty (player, "current-ao", [output] (const void* data) {
	return *static_cast<char* const*> (data) == output;
    });
}

bool waitForEnd (mpv_handle* player) {
    return waitForProperty (player, "eof-reached", [] (const void* data) { return *static_cast<const int*> (data) != 0; });
}

float peakOf (const std::filesystem::path& capture) {
    const std::string bytes = WallpaperEngine::Testing::readFile (capture);
    float peak = 0.0f;

    for (std::size_t offset = 0; offset + sizeof (float) <= bytes.size (); offset += sizeof (float)) {
	float sample = 0.0f;

	std::memcpy (&sample, bytes.data () + offset, sizeof (sample));
	peak = std::max (peak, std::abs (sample));
    }

    return peak;
}

float peakAfterSwitch (double volume) {
    const Scratch scratch;
    const auto capture = scratch.root / "capture.raw";
    Player player = startOnNullOutput (capture, volume);

    REQUIRE (waitForOutput (player.get (), "null"));
    REQUIRE (mpv_set_property_string (player.get (), "audio-device", "pcm") >= 0);
    REQUIRE (waitForOutput (player.get (), "pcm"));
    REQUIRE (waitForEnd (player.get ()));

    player.reset ();

    return peakOf (capture);
}
}

TEST_CASE ("The video volume survives a switch of the audio output", "[audio-output]") {
    const float full = peakAfterSwitch (100.0);

    REQUIRE (full > 0.0f);

    CHECK (peakAfterSwitch (50.0) == Catch::Approx (full * 0.125f).epsilon (0.02));
    CHECK (peakAfterSwitch (0.0) == 0.0f);
}
