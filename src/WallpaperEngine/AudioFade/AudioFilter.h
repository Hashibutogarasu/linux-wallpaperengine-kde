#pragma once

#include <span>

namespace WallpaperEngine::AudioFade {
class AudioFilter {
public:
    virtual ~AudioFilter () = default;

    virtual void process (std::span<const float> input, std::span<float> output, int channels) = 0;
    virtual void reset () = 0;
};
}
