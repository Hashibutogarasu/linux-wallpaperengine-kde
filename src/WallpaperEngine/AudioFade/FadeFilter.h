#pragma once

#include "AudioFilter.h"

#include <cstddef>

namespace WallpaperEngine::AudioFade {
class FadeFilter final : public AudioFilter {
public:
    FadeFilter (int sampleRate, int durationMs, bool audible = true);

    void setDuration (int durationMs);
    void setAudible (bool audible);
    void fadeIn () { this->setAudible (true); }
    void fadeOut () { this->setAudible (false); }

    [[nodiscard]] bool audible () const { return this->m_target >= 1.0f; }
    [[nodiscard]] float gain () const { return this->m_gain; }
    [[nodiscard]] bool settled () const { return this->m_gain == this->m_target; }
    [[nodiscard]] bool silent () const { return this->m_gain <= 0.0f; }
    [[nodiscard]] bool fadingOut () const { return this->m_target <= 0.0f && this->m_gain > 0.0f; }

    float advance (std::size_t frames);

    void process (std::span<const float> input, std::span<float> output, int channels) override;
    void reset () override;

private:
    [[nodiscard]] float step () const;

    int m_sampleRate;
    int m_durationMs;
    float m_gain;
    float m_target;
};
}
