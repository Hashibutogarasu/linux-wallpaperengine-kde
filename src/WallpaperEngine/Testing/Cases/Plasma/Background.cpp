#include "Support.h"

using namespace PlasmaTest;

TEST_CASE ("the Plasma helper hands the engine the background the user had before this wallpaper", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "pictures" / "my picture.png", "png");
    helper.writeAppletsrc ("org.linuxwallpaperengine.kde", (helper.root / "pictures" / "my%20picture.png").string ());
    helper.play ();

    REQUIRE (has (helper.engineArguments (), "--background-file"));

    const auto project = helper.backgroundProject ();

    REQUIRE (fs::exists (project / "project.json"));
    CHECK (fs::is_regular_file (project / "my picture.png"));
    CHECK_FALSE (fs::is_symlink (project / "my picture.png"));
    CHECK (readFile (project / "project.json").find ("image") != std::string::npos);
}

TEST_CASE ("the Plasma helper hands the engine how the user had the background fitted", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "pictures" / "bg.png", "png");
    helper.writeAppletsrc ("org.linuxwallpaperengine.kde", (helper.root / "pictures" / "bg.png").string (), "FillMode=6\nColor=51,102,153\n");
    helper.play ();

    const auto lines = helper.backgroundLines ();

    REQUIRE (lines.size () == 3);
    CHECK (lines[1] == "center");
    CHECK (lines[2] == "336699");
}

TEST_CASE ("the Plasma helper fits the background like Plasma does when the user never chose a mode", "[plasma]") {
    const Helper helper;

    writeFile (helper.root / "pictures" / "bg.png", "png");
    helper.writeAppletsrc ("org.linuxwallpaperengine.kde", (helper.root / "pictures" / "bg.png").string ());
    helper.play ();

    const auto lines = helper.backgroundLines ();

    REQUIRE (lines.size () >= 2);
    CHECK (lines[1] == "fill");
}

TEST_CASE ("the Plasma helper leaves the background out when the user has none to go back to", "[plasma]") {
    const Helper helper;

    helper.play ();

    CHECK_FALSE (has (helper.engineArguments (), "--background-file"));
}

TEST_CASE ("the Plasma helper reads the latest background of the user when the wallpaper stops", "[plasma]") {
    const Helper helper;

    helper.keepRunning ();
    writeFile (helper.root / "pictures" / "first.png", "first");
    writeFile (helper.root / "pictures" / "second.png", "second");
    helper.writeAppletsrc ("org.linuxwallpaperengine.kde", (helper.root / "pictures" / "first.png").string ());
    helper.play ();

    const auto before = helper.backgroundProject ();

    helper.writeAppletsrc ("org.linuxwallpaperengine.kde", (helper.root / "pictures" / "second.png").string ());
    helper.execute ("stop eDP-1");

    CHECK (helper.backgroundProject () != before);
    CHECK (readFile (helper.backgroundProject () / "second.png") == "second");
}

TEST_CASE ("the Plasma helper finds the background of the user after the wallpaper type was switched", "[plasma]") {
    const Helper helper;

    helper.keepRunning ();
    writeFile (helper.root / "pictures" / "old.png", "old");
    writeFile (helper.root / "pictures" / "new.png", "new");
    helper.writeAppletsrc ("org.linuxwallpaperengine.kde", (helper.root / "pictures" / "old.png").string ());
    helper.play ();

    helper.writeAppletsrc ("org.kde.image", (helper.root / "pictures" / "new.png").string ());
    helper.execute ("stop eDP-1");

    CHECK (readFile (helper.backgroundProject () / "new.png") == "new");
}
