#include "VolumeRamp.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace WallpaperEngine::AudioFade;

VolumeRamp::VolumeRamp (double value) : m_from (value), m_to (value), m_value (value) { }

void VolumeRamp::jump (double value) {
    this->m_from = this->m_to = this->m_value = value;
    this->m_durationMs = 0;
    this->m_elapsedMs = 0;
}

void VolumeRamp::ramp (double target, int durationMs) {
    if (durationMs <= 0) {
	this->jump (target);
	return;
    }

    this->m_from = this->m_value;
    this->m_to = target;
    this->m_durationMs = durationMs;
    this->m_elapsedMs = 0;
}

void VolumeRamp::advance (int milliseconds) {
    if (this->settled () || milliseconds <= 0) {
	return;
    }

    this->m_elapsedMs += milliseconds;

    const double progress = std::min (static_cast<double> (this->m_elapsedMs) / this->m_durationMs, 1.0);

    if (progress >= 1.0) {
	this->m_value = this->m_to;
	return;
    }

    this->m_value = this->m_from + (this->m_to - this->m_from) * std::sin (progress * std::numbers::pi / 2.0);
}
