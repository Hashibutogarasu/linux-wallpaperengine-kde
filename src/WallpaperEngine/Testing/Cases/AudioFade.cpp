#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "WallpaperEngine/AudioFade/FadeFilter.h"

#include <vector>

using WallpaperEngine::AudioFade::FadeFilter;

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

TEST_CASE ("FadeFilter without a duration switches at once") {
    FadeFilter filter (1000, 0);

    filter.fadeOut ();

    CHECK (filter.advance (1) == 0.0f);
}
