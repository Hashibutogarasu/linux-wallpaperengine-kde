#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "Support.h"

using namespace PlasmaTest;

TEST_CASE ("the Plasma helper changes the volume and the mute of a running engine without restarting it", "[plasma]") {
    const Helper helper;

    helper.keepRunning ();
    helper.play ();

    const auto pid = readFile (helper.state ("pid"));

    helper.adjust ("fill true 0 /lwe/assets 100 true false");

    CHECK_FALSE (fs::exists (helper.root / "arguments"));
    CHECK (helper.signals () == "usr1\n");
    CHECK (readFile (helper.state ("control")) == "volume=0\n");
    CHECK (readFile (helper.state ("pid")) == pid);
}

TEST_CASE ("the Plasma helper restarts the engine when a setting that cannot change live changes", "[plasma]") {
    const Helper helper;

    helper.keepRunning ();
    helper.play ();
    helper.play ("fill false 0 /lwe/assets 100 false false");

    CHECK_FALSE (Parsed (helper.engineArguments ()).context->settings.audio.fade.enabled);
}

TEST_CASE ("the Plasma helper stops the engine when the process that started its guard goes away", "[plasma]") {
    const Helper helper;

    helper.keepRunning ();
    helper.play ();
    REQUIRE (helper.engineRuns ());

    const auto fifo = helper.root / "guard-input";

    REQUIRE (mkfifo (fifo.c_str (), 0600) == 0);
    REQUIRE (
	std::system (("timeout 20 '" + helper.script ().string () + "' guard eDP-1 <'" + fifo.string () + "' >/dev/null 2>&1 &")
			 .c_str ())
	== 0
    );

    const int writer = open (fifo.c_str (), O_WRONLY);

    REQUIRE (writer >= 0);
    std::this_thread::sleep_for (500ms);
    CHECK (helper.engineRuns ());

    close (writer);

    for (int attempt = 0; attempt < 100 && helper.engineRuns (); ++attempt) {
	std::this_thread::sleep_for (50ms);
    }

    CHECK_FALSE (helper.engineRuns ());
}

TEST_CASE ("the Plasma helper waits for a stopping engine before it starts the next one", "[plasma]") {
    const Helper helper;

    helper.keepRunning ();
    helper.play ();

    const auto before = readFile (helper.state ("pid"));

    writeFile (helper.state ("stopping"), "");

    std::thread release ([&helper] {
	std::this_thread::sleep_for (300ms);
	fs::remove (helper.state ("stopping"));
	std::system (("kill " + readFile (helper.state ("pid"))).c_str ());
    });

    helper.play ();
    release.join ();

    CHECK (readFile (helper.state ("pid")) != before);
}
