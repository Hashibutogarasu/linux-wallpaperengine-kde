#include "LoopCrossfade.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace WallpaperEngine::AudioFade;

LoopCrossfade::LoopCrossfade (bool enabled, int durationMs) :
    m_enabled (enabled), m_durationMs (std::max (durationMs, 0)) { }

void LoopCrossfade::configure (bool enabled, int durationMs) {
    this->m_enabled = enabled;
    this->m_durationMs = std::max (durationMs, 0);

    if (!enabled) {
	this->m_atEnd = false;
	this->m_atStart = false;
	this->m_wrapped = false;
    }
}

void LoopCrossfade::setRange (double start, double end) {
    this->m_start = start;
    this->m_end = end;
    this->m_known = end > start;
}

double LoopCrossfade::window () const {
    const double wanted = this->m_durationMs / 1000.0;

    return std::min (wanted, (this->m_end - this->m_start) / 4.0);
}

void LoopCrossfade::update (double position) {
    const double previous = this->m_position;

    this->m_position = position;

    if (!this->m_enabled || !this->m_known || this->window () <= 0.0) {
	this->m_atEnd = false;
	this->m_atStart = false;
	return;
    }

    const double window = this->window ();

    if (this->m_atEnd && position < previous) {
	this->m_atEnd = false;
	this->m_atStart = true;
	this->m_wrapped = true;
    }

    if (this->m_atStart) {
	this->m_progress = (position - this->m_start) / window;

	if (this->m_progress >= 1.0 || this->m_progress < 0.0) {
	    this->m_atStart = false;
	}

	return;
    }

    const double entering = this->m_end - window;

    this->m_atEnd = position >= entering && position <= this->m_end;
    this->m_progress = this->m_atEnd ? (position - entering) / window : 0.0;
}

bool LoopCrossfade::takeWrap () {
    const bool wrapped = this->m_wrapped;

    this->m_wrapped = false;

    return wrapped;
}

double LoopCrossfade::audioGain () const {
    const double progress = std::clamp (this->m_progress, 0.0, 1.0);

    if (this->m_atEnd) {
	return std::cos (progress * std::numbers::pi / 2.0);
    }

    if (this->m_atStart) {
	return std::sin (progress * std::numbers::pi / 2.0);
    }

    return 1.0;
}

double LoopCrossfade::oldFrameWeight () const {
    if (!this->m_atStart) {
	return 0.0;
    }

    return std::cos (std::clamp (this->m_progress, 0.0, 1.0) * std::numbers::pi / 2.0);
}
