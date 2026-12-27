#include "FadeFilter.h"

#include <algorithm>
#include <cmath>

using namespace WallpaperEngine::AudioFade;

FadeFilter::FadeFilter (int sampleRate, int durationMs, bool audible) :
    m_sampleRate (std::max (sampleRate, 1)), m_durationMs (std::max (durationMs, 0)), m_gain (audible ? 1.0f : 0.0f),
    m_target (audible ? 1.0f : 0.0f) { }

void FadeFilter::setDuration (int durationMs) { this->m_durationMs = std::max (durationMs, 0); }

void FadeFilter::setAudible (bool audible) { this->m_target = audible ? 1.0f : 0.0f; }

float FadeFilter::step () const {
    const double frames = static_cast<double> (this->m_sampleRate) * this->m_durationMs / 1000.0;

    return frames < 1.0 ? 1.0f : static_cast<float> (1.0 / frames);
}

float FadeFilter::advance (std::size_t frames) {
    const float delta = this->step () * static_cast<float> (frames);

    if (std::abs (this->m_target - this->m_gain) <= delta * 1.001f) {
	this->m_gain = this->m_target;
    } else if (this->m_gain < this->m_target) {
	this->m_gain += delta;
    } else {
	this->m_gain -= delta;
    }

    return this->m_gain;
}

void FadeFilter::process (std::span<const float> input, std::span<float> output, int channels) {
    if (channels < 1) {
	return;
    }

    const std::size_t frames = std::min (input.size (), output.size ()) / static_cast<std::size_t> (channels);

    if (this->settled ()) {
	for (std::size_t i = 0; i < frames * channels; i++) {
	    output[i] = input[i] * this->m_gain;
	}

	return;
    }

    for (std::size_t frame = 0; frame < frames; frame++) {
	const float gain = this->advance (1);

	for (int channel = 0; channel < channels; channel++) {
	    const std::size_t index = frame * channels + channel;

	    output[index] = input[index] * gain;
	}
    }
}

void FadeFilter::reset () { this->m_gain = this->m_target; }
