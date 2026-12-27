#pragma once

#include <cstdint>
#include <mpv/render.h>

namespace WallpaperEngine::VideoPlayback::MPV {
class FirstFrame {
public:
    void note (uint64_t flags) {
	if ((flags & MPV_RENDER_FRAME_INFO_PRESENT) && !(flags & MPV_RENDER_FRAME_INFO_REDRAW)) {
	    this->m_seen = true;
	}
    }

    void reset () { this->m_seen = false; }

    [[nodiscard]] bool seen () const { return this->m_seen; }

private:
    bool m_seen = false;
};
}
