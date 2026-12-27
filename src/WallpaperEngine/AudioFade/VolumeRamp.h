#pragma once

namespace WallpaperEngine::AudioFade {
class VolumeRamp {
public:
    explicit VolumeRamp (double value = 0.0);

    void jump (double value);
    void ramp (double target, int durationMs);
    void advance (int milliseconds);

    [[nodiscard]] double value () const { return this->m_value; }
    [[nodiscard]] double target () const { return this->m_to; }
    [[nodiscard]] bool settled () const { return this->m_value == this->m_to; }

private:
    double m_from;
    double m_to;
    double m_value;
    int m_durationMs = 0;
    int m_elapsedMs = 0;
};
}
