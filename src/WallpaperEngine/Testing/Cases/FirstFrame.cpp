#include <catch2/catch_test_macros.hpp>

#include "WallpaperEngine/VideoPlayback/MPV/FirstFrame.h"

using WallpaperEngine::VideoPlayback::MPV::FirstFrame;

TEST_CASE ("A video has no frame before mpv has a picture to draw") {
    FirstFrame frame;

    frame.note (0);

    CHECK_FALSE (frame.seen ());
}

TEST_CASE ("A redraw of nothing is not the first frame") {
    FirstFrame frame;

    frame.note (MPV_RENDER_FRAME_INFO_PRESENT | MPV_RENDER_FRAME_INFO_REDRAW);

    CHECK_FALSE (frame.seen ());
}

TEST_CASE ("The first decoded picture is the first frame and stays so") {
    FirstFrame frame;

    frame.note (MPV_RENDER_FRAME_INFO_PRESENT);
    CHECK (frame.seen ());

    frame.note (MPV_RENDER_FRAME_INFO_PRESENT | MPV_RENDER_FRAME_INFO_REDRAW);
    CHECK (frame.seen ());
}

TEST_CASE ("A restarted player waits for its first frame again") {
    FirstFrame frame;

    frame.note (MPV_RENDER_FRAME_INFO_PRESENT);
    frame.reset ();

    CHECK_FALSE (frame.seen ());
}
