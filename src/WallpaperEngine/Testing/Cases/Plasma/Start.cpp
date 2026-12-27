#include <catch2/catch_approx.hpp>

#include "Support.h"

using namespace PlasmaTest;
using Catch::Approx;

TEST_CASE ("the Plasma helper starts a video at the full volume the plugin asks for", "[plasma]") {
    const Helper helper;

    helper.play ("fill false 0 /lwe/assets 100");

    const auto arguments = helper.engineArguments ();
    const Parsed parsed (arguments);

    CHECK (valueOf (arguments, "--screen-root") == "eDP-1");
    CHECK (parsed.context->settings.audio.enabled);
    CHECK (parsed.mpvVolume () == Approx (100.0));
}

TEST_CASE ("the Plasma helper scales the volume of the plugin to the engine's range", "[plasma]") {
    const Helper helper;

    helper.play ("fill false 0 /lwe/assets 50");

    CHECK (Parsed (helper.engineArguments ()).mpvVolume () == Approx (50.0).margin (1.0));
}

TEST_CASE ("the Plasma helper mutes the wallpaper only when asked to and keeps its audio switchable", "[plasma]") {
    const Helper helper;

    helper.play ("fill true 0 /lwe/assets 100");

    const Parsed parsed (helper.engineArguments ());

    CHECK (parsed.context->settings.audio.enabled);
    CHECK (parsed.mpvVolume () == Approx (0.0));
}

TEST_CASE ("the Plasma helper turns the fade effect on and off as the plugin asks", "[plasma]") {
    const Helper helper;

    helper.play ("fill false 0 /lwe/assets 100 true");
    CHECK (Parsed (helper.engineArguments ()).context->settings.audio.fade.enabled);

    helper.play ("fill false 0 /lwe/assets 100 false");
    CHECK_FALSE (Parsed (helper.engineArguments ()).context->settings.audio.fade.enabled);
}

TEST_CASE ("the Plasma helper turns the loop crossfade on only when the plugin asks for it", "[plasma]") {
    const Helper helper;

    helper.play ("fill false 0 /lwe/assets 100 true true");
    CHECK (Parsed (helper.engineArguments ()).context->settings.audio.loopCrossfade.enabled);

    helper.play ("fill false 0 /lwe/assets 100 true false");
    CHECK_FALSE (Parsed (helper.engineArguments ()).context->settings.audio.loopCrossfade.enabled);
}

TEST_CASE ("the Plasma helper gives a single video a project folder the engine can read it from", "[plasma]") {
    const Helper helper;

    helper.play ();

    const fs::path folder = valueOf (helper.engineArguments (), "--bg");

    REQUIRE (fs::exists (folder / "project.json"));
    CHECK_FALSE (fs::is_symlink (folder / "clip.mp4"));
    CHECK (readFile (folder / "clip.mp4") == "video");
}

TEST_CASE ("the Plasma helper finds the assets in a Steam on a mounted Windows partition", "[plasma]") {
    const Helper helper (true);

    helper.play ("fill false 0 '' 100");

    CHECK (
	valueOf (helper.engineArguments (), "--assets-dir")
	== (helper.root / "Program Files (x86)" / "Steam" / "steamapps" / "common" / "wallpaper_engine" / "assets").string ()
    );
}

TEST_CASE ("the Plasma helper leaves the assets to the engine when it finds none", "[plasma]") {
    const Helper helper;

    helper.play ("fill false 0 '' 100");

    CHECK_FALSE (has (helper.engineArguments (), "--assets-dir"));
}

TEST_CASE ("the Plasma helper hands the assets folder it was given to the engine", "[plasma]") {
    const Helper helper;

    helper.play ("fill false 0 '/lwe/assets folder' 100");

    CHECK (valueOf (helper.engineArguments (), "--assets-dir") == "/lwe/assets folder");
}

TEST_CASE ("the Plasma helper takes the preview of a project folder as its thumbnail", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "project" / "preview.jpg", "jpeg");
    helper.execute ("thumbnail '" + (helper.root / "project").string () + "' >'" + (helper.root / "thumbnail").string () + "'");

    CHECK (readFile (helper.root / "thumbnail") == (helper.root / "project" / "preview.jpg").string ());
}
