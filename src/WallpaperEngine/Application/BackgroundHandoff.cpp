#include "BackgroundHandoff.h"

#include <cctype>

using namespace WallpaperEngine::Application;

namespace {
std::string trimmed (std::string line) {
    while (!line.empty () && std::isspace (static_cast<unsigned char> (line.back ()))) {
	line.pop_back ();
    }

    return line;
}

std::optional<std::string> optionalLine (std::istream& in) {
    std::string line;

    if (!std::getline (in, line)) {
	return std::nullopt;
    }

    line = trimmed (std::move (line));

    if (line.empty ()) {
	return std::nullopt;
    }

    return line;
}
}

BackgroundSpec WallpaperEngine::Application::readBackgroundSpec (std::istream& in) {
    BackgroundSpec spec;

    spec.project = optionalLine (in).value_or ("");
    spec.scaling = optionalLine (in);
    spec.color = optionalLine (in);

    return spec;
}

BackgroundHandoff::BackgroundHandoff (bool hasBackground, int warmFrames, int leaveFrames) :
    m_hasBackground (hasBackground), m_warmFrames (warmFrames), m_leaveFrames (leaveFrames),
    m_phase (hasBackground ? Phase::Entering : Phase::Playing) { }

BackgroundHandoff::Action BackgroundHandoff::next (bool stopRequested, bool settled, bool paused) {
    switch (this->m_phase) {
	case Phase::Entering:
	    if (stopRequested) {
		return Action::Quit;
	    }

	    if (paused) {
		return Action::Wait;
	    }

	    if (++this->m_frames >= this->m_warmFrames && (settled || this->m_frames >= this->m_leaveFrames)) {
		this->m_phase = Phase::Playing;
		return Action::ShowWallpaper;
	    }

	    return Action::Wait;

	case Phase::Playing:
	    if (!stopRequested) {
		return Action::Wait;
	    }

	    if (!this->m_hasBackground || paused) {
		return Action::Quit;
	    }

	    this->m_phase = Phase::Leaving;
	    this->m_frames = 0;
	    return Action::ShowBackground;

	case Phase::Leaving:
	    if (settled || ++this->m_frames >= this->m_leaveFrames) {
		return Action::Quit;
	    }

	    return Action::Wait;
    }

    return Action::Wait;
}
