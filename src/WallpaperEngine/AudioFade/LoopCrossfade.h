#pragma once

namespace WallpaperEngine::AudioFade {
class LoopCrossfade {
public:
    explicit LoopCrossfade (bool enabled = false, int durationMs = 1000);

    void configure (bool enabled, int durationMs);
    void setRange (double start, double end);
    void update (double position);

    [[nodiscard]] bool enabled () const { return this->m_enabled; }
    [[nodiscard]] bool atEnd () const { return this->m_atEnd; }
    [[nodiscard]] bool atStart () const { return this->m_atStart; }
    [[nodiscard]] bool crossfading () const { return this->m_atEnd || this->m_atStart; }
    [[nodiscard]] bool takeWrap ();

    [[nodiscard]] double audioGain () const;
    [[nodiscard]] double oldFrameWeight () const;

private:
    [[nodiscard]] double window () const;

    bool m_enabled;
    int m_durationMs;
    double m_start = 0.0;
    double m_end = 0.0;
    double m_position = 0.0;
    bool m_known = false;
    bool m_atEnd = false;
    bool m_atStart = false;
    bool m_wrapped = false;
    double m_progress = 0.0;
};
}
