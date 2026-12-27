#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "WallpaperEngine/AudioFade/FadeFilter.h"
#include "WallpaperEngine/AudioFade/LoopCrossfade.h"
#include "WallpaperEngine/AudioFade/VolumeRamp.h"

#include <vector>

using WallpaperEngine::AudioFade::FadeFilter;
using WallpaperEngine::AudioFade::LoopCrossfade;
using WallpaperEngine::AudioFade::VolumeRamp;

TEST_CASE ("FadeFilter passes audio through at full gain") {
    FadeFilter filter (1000, 100);
    const std::vector<float> input { 0.5f, -0.5f, 0.25f, -0.25f };
    std::vector<float> output (input.size ());

    filter.process (input, output, 2);

    CHECK (output == input);
}

TEST_CASE ("FadeFilter fades out over its duration") {
    FadeFilter filter (1000, 100);
    const std::vector<float> input (200, 1.0f);
    std::vector<float> output (input.size ());

    filter.fadeOut ();
    filter.process (input, output, 2);

    CHECK (output.front () == Catch::Approx (0.99f));
    CHECK (output[98] == Catch::Approx (0.5f).margin (0.001));
    CHECK (output[198] == 0.0f);
    CHECK (output[199] == 0.0f);
    CHECK (filter.silent ());
    CHECK (filter.settled ());
}

TEST_CASE ("FadeFilter fades back in and can work in place") {
    FadeFilter filter (1000, 100, false);
    std::vector<float> buffer (100, 1.0f);

    filter.fadeIn ();
    filter.process (buffer, buffer, 1);

    CHECK (buffer.front () == Catch::Approx (0.01f));
    CHECK (buffer.back () == Catch::Approx (1.0f));
    CHECK (filter.audible ());
}

TEST_CASE ("FadeFilter reports a fade out in progress until the audio is silent") {
    FadeFilter filter (1000, 100);

    CHECK_FALSE (filter.fadingOut ());

    filter.fadeOut ();
    CHECK (filter.fadingOut ());

    filter.advance (50);
    CHECK (filter.fadingOut ());
    CHECK_FALSE (filter.silent ());

    filter.advance (60);
    CHECK_FALSE (filter.fadingOut ());
    CHECK (filter.silent ());
}

TEST_CASE ("FadeFilter stops fading out when the fade is turned around") {
    FadeFilter filter (1000, 100);

    filter.fadeOut ();
    filter.advance (30);
    filter.fadeIn ();

    CHECK_FALSE (filter.fadingOut ());
    CHECK (filter.audible ());
    CHECK (filter.advance (10) > 0.7f);
}

TEST_CASE ("FadeFilter that starts silent is not fading out") {
    const FadeFilter filter (1000, 100, false);

    CHECK_FALSE (filter.fadingOut ());
    CHECK (filter.silent ());
}

TEST_CASE ("FadeFilter without a duration switches at once") {
    FadeFilter filter (1000, 0);

    filter.fadeOut ();

    CHECK (filter.advance (1) == 0.0f);
}

TEST_CASE ("VolumeRamp reaches its target step by step without overshooting") {
    VolumeRamp ramp (0.0);

    ramp.ramp (100.0, 200);

    CHECK_FALSE (ramp.settled ());
    CHECK (ramp.value () < ramp.target ());

    double before = ramp.value ();

    for (int step = 0; step < 10; step++) {
	ramp.advance (20);

	CHECK (ramp.value () >= before);
	CHECK (ramp.value () <= ramp.target ());
	before = ramp.value ();
    }

    CHECK (ramp.settled ());
    CHECK (ramp.value () == ramp.target ());
}

TEST_CASE ("VolumeRamp turns around from where it is") {
    VolumeRamp ramp (80.0);

    ramp.ramp (0.0, 200);
    ramp.advance (100);

    const double middle = ramp.value ();

    CHECK_FALSE (ramp.settled ());

    ramp.ramp (80.0, 200);

    CHECK (ramp.value () == middle);

    ramp.advance (400);

    CHECK (ramp.settled ());
    CHECK (ramp.value () == ramp.target ());
}

TEST_CASE ("VolumeRamp without a duration jumps to the target") {
    VolumeRamp ramp (10.0);

    ramp.ramp (70.0, 0);

    CHECK (ramp.settled ());
    CHECK (ramp.value () == ramp.target ());
}

TEST_CASE ("LoopCrossfade does nothing while it is switched off") {
    LoopCrossfade crossfade (false, 1000);

    crossfade.setRange (0.0, 10.0);

    for (const double position : { 1.0, 5.0, 9.5, 9.9, 0.2, 0.5 }) {
	crossfade.update (position);

	CHECK_FALSE (crossfade.crossfading ());
	CHECK_FALSE (crossfade.takeWrap ());
    }
}

TEST_CASE ("LoopCrossfade crossfades at the end and at the start of the loop and nowhere else") {
    LoopCrossfade crossfade (true, 1000);

    crossfade.setRange (0.0, 10.0);

    crossfade.update (0.2);
    CHECK_FALSE (crossfade.crossfading ());

    crossfade.update (5.0);
    CHECK_FALSE (crossfade.crossfading ());

    crossfade.update (9.5);
    CHECK (crossfade.atEnd ());
    CHECK_FALSE (crossfade.atStart ());

    crossfade.update (0.2);
    CHECK (crossfade.atStart ());
    CHECK_FALSE (crossfade.atEnd ());

    crossfade.update (3.0);
    CHECK_FALSE (crossfade.crossfading ());
}

TEST_CASE ("LoopCrossfade reports the wrap once") {
    LoopCrossfade crossfade (true, 1000);

    crossfade.setRange (0.0, 10.0);
    crossfade.update (9.5);

    CHECK_FALSE (crossfade.takeWrap ());

    crossfade.update (0.1);

    CHECK (crossfade.takeWrap ());
    CHECK_FALSE (crossfade.takeWrap ());
}

TEST_CASE ("LoopCrossfade follows a loop that does not start at zero") {
    LoopCrossfade crossfade (true, 1000);

    crossfade.setRange (4.0, 8.0);

    crossfade.update (5.0);
    CHECK_FALSE (crossfade.crossfading ());

    crossfade.update (7.5);
    CHECK (crossfade.atEnd ());

    crossfade.update (4.1);
    CHECK (crossfade.atStart ());
}

TEST_CASE ("LoopCrossfade does not start before the length of the loop is known") {
    LoopCrossfade crossfade (true, 1000);

    crossfade.update (0.5);
    crossfade.update (9.9);
    crossfade.update (0.1);

    CHECK_FALSE (crossfade.crossfading ());
}
