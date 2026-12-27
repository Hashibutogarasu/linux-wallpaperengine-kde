#include <catch2/catch_test_macros.hpp>

#include <sstream>

#include "WallpaperEngine/Application/BackgroundHandoff.h"

using WallpaperEngine::Application::BackgroundHandoff;
using WallpaperEngine::Application::readBackgroundSpec;
using Action = BackgroundHandoff::Action;

namespace {
Action frames (BackgroundHandoff& handoff, int count, bool stop, bool settled, bool paused = false) {
    Action last = Action::Wait;

    for (int frame = 0; frame < count; frame++) {
	const Action action = handoff.next (stop, settled, paused);

	if (action != Action::Wait) {
	    return action;
	}

	last = action;
    }

    return last;
}
}

TEST_CASE ("The background file names the picture project and how the user had it fitted") {
    std::istringstream file ("/projects/picture\nfill\n336699\n");

    const auto spec = readBackgroundSpec (file);

    CHECK (spec.project == "/projects/picture");
    CHECK (spec.scaling == "fill");
    CHECK (spec.color == "336699");
}

TEST_CASE ("The background file may hold the picture project alone") {
    std::istringstream file ("/projects/picture\n");

    const auto spec = readBackgroundSpec (file);

    CHECK (spec.project == "/projects/picture");
    CHECK_FALSE (spec.scaling.has_value ());
    CHECK_FALSE (spec.color.has_value ());
}

TEST_CASE ("The wallpaper fades in from the old background once it was shown, and only once") {
    BackgroundHandoff handoff (true);

    CHECK (handoff.startsWithBackground ());
    CHECK (frames (handoff, 1, false, true) == Action::Wait);
    CHECK (frames (handoff, 5, false, true) == Action::ShowWallpaper);
    CHECK (frames (handoff, 50, false, true) == Action::Wait);
    CHECK_FALSE (handoff.startsWithBackground ());
}

TEST_CASE ("The wallpaper does not replace the old background before that is on screen") {
    BackgroundHandoff handoff (true);

    CHECK (frames (handoff, 50, false, false) == Action::Wait);
    CHECK (frames (handoff, 1, false, true) == Action::ShowWallpaper);
}

TEST_CASE ("The wallpaper replaces an old background that never settles after a while") {
    BackgroundHandoff handoff (true, 2, 30);

    CHECK (frames (handoff, 100, false, false) == Action::ShowWallpaper);
}

TEST_CASE ("Without an old background the wallpaper simply starts") {
    BackgroundHandoff handoff (false);

    CHECK_FALSE (handoff.startsWithBackground ());
    CHECK (frames (handoff, 50, false, true) == Action::Wait);
}

TEST_CASE ("A stop fades out to the background and quits when that is done") {
    BackgroundHandoff handoff (true);

    REQUIRE (frames (handoff, 5, false, true) == Action::ShowWallpaper);

    CHECK (handoff.next (true, true, false) == Action::ShowBackground);
    CHECK (handoff.next (true, false, false) == Action::Wait);
    CHECK (handoff.next (true, false, false) == Action::Wait);
    CHECK (handoff.next (true, true, false) == Action::Quit);
}

TEST_CASE ("A stop fades out to the background only once") {
    BackgroundHandoff handoff (true);

    REQUIRE (frames (handoff, 5, false, true) == Action::ShowWallpaper);
    REQUIRE (handoff.next (true, true, false) == Action::ShowBackground);

    for (int frame = 0; frame < 20; frame++) {
	CHECK (handoff.next (true, false, false) != Action::ShowBackground);
    }
}

TEST_CASE ("A stop quits at once without a background to fade to") {
    BackgroundHandoff handoff (false);

    CHECK (handoff.next (true, true, false) == Action::Quit);
}

TEST_CASE ("A stop while the wallpaper is paused quits at once, nothing is on screen to fade") {
    BackgroundHandoff handoff (true);

    REQUIRE (frames (handoff, 5, false, true) == Action::ShowWallpaper);

    CHECK (handoff.next (true, true, true) == Action::Quit);
}

TEST_CASE ("A stop while the old background is still showing quits at once") {
    BackgroundHandoff handoff (true);

    CHECK (handoff.next (true, false, false) == Action::Quit);
}

TEST_CASE ("A fade out that never settles still ends") {
    BackgroundHandoff handoff (true, 2, 30);

    REQUIRE (frames (handoff, 5, false, true) == Action::ShowWallpaper);
    REQUIRE (handoff.next (true, false, false) == Action::ShowBackground);

    CHECK (frames (handoff, 100, true, false) == Action::Quit);
}
