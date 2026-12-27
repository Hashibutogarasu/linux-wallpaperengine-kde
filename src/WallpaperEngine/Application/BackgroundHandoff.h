#pragma once

#include <istream>
#include <optional>
#include <string>

namespace WallpaperEngine::Application {
struct BackgroundSpec {
    std::string project;
    std::optional<std::string> scaling;
    std::optional<std::string> color;
};

BackgroundSpec readBackgroundSpec (std::istream& in);

class BackgroundHandoff {
public:
    enum class Action { Wait, ShowWallpaper, ShowBackground, Quit };

    explicit BackgroundHandoff (bool hasBackground = false, int warmFrames = 2, int leaveFrames = 600);

    [[nodiscard]] bool startsWithBackground () const { return this->m_hasBackground && this->m_phase == Phase::Entering; }

    Action next (bool stopRequested, bool settled, bool paused);

private:
    enum class Phase { Entering, Playing, Leaving };

    bool m_hasBackground;
    int m_warmFrames;
    int m_leaveFrames;
    int m_frames = 0;
    Phase m_phase;
};
}
