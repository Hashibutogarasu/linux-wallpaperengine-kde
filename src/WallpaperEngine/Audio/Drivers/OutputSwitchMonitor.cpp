#include "OutputSwitchMonitor.h"

#include <unistd.h>

using namespace WallpaperEngine::Audio::Drivers;

namespace {
constexpr auto RETRY_DELAY = std::chrono::seconds (2);
constexpr auto SETTLE_TIME = std::chrono::seconds (1);

void release (pa_operation* operation) {
    if (operation != nullptr) {
	pa_operation_unref (operation);
    }
}
}

OutputSwitchMonitor::OutputSwitchMonitor () {
    this->m_loop = pa_mainloop_new ();
    this->connect ();
}

OutputSwitchMonitor::~OutputSwitchMonitor () {
    this->disconnect ();

    if (this->m_loop) {
	pa_mainloop_free (this->m_loop);
    }
}

void OutputSwitchMonitor::connect () {
    this->m_context = pa_context_new (pa_mainloop_get_api (this->m_loop), "wallpaperengine-output-switch");

    pa_context_set_state_callback (this->m_context, onState, this);
    pa_context_set_subscribe_callback (this->m_context, onEvent, this);

    pa_context_connect (this->m_context, nullptr, PA_CONTEXT_NOAUTOSPAWN, nullptr);
}

void OutputSwitchMonitor::disconnect () {
    if (this->m_context == nullptr) {
	return;
    }

    pa_context_set_state_callback (this->m_context, nullptr, nullptr);
    pa_context_set_subscribe_callback (this->m_context, nullptr, nullptr);
    pa_context_disconnect (this->m_context);
    pa_context_unref (this->m_context);

    this->m_context = nullptr;
    this->m_levels.clear ();
}

void OutputSwitchMonitor::update () {
    for (int i = 0; i < 32 && pa_mainloop_iterate (this->m_loop, 0, nullptr) > 0; i++) { }

    if (this->m_context == nullptr) {
	return;
    }

    const auto state = pa_context_get_state (this->m_context);
    const auto now = std::chrono::steady_clock::now ();

    if ((state == PA_CONTEXT_FAILED || state == PA_CONTEXT_TERMINATED) && now >= this->m_retryAt) {
	this->disconnect ();
	this->connect ();
	this->m_retryAt = now + RETRY_DELAY;
    }
}

void OutputSwitchMonitor::defaultSink (const std::string& name) {
    if (name == this->m_defaultSink) {
	return;
    }

    if (!this->m_defaultSink.empty ()) {
	this->m_held = true;
	this->m_switchedAt = std::chrono::steady_clock::now ();
	this->m_levels.erase ("sink:" + name);
    }

    this->m_defaultSink = name;
}

void OutputSwitchMonitor::level (const std::string& target, const pa_cvolume& volume, const int mute) {
    const uint64_t value = (static_cast<uint64_t> (pa_cvolume_avg (&volume)) << 1) | (mute != 0 ? 1 : 0);
    const auto [known, added] = this->m_levels.try_emplace (target, value);

    if (added || known->second == value) {
	return;
    }

    known->second = value;

    if (std::chrono::steady_clock::now () - this->m_switchedAt >= SETTLE_TIME) {
	this->m_held = false;
    }
}

void OutputSwitchMonitor::onState (pa_context* context, void* userdata) {
    auto* self = static_cast<OutputSwitchMonitor*> (userdata);

    if (pa_context_get_state (context) != PA_CONTEXT_READY) {
	return;
    }

    release (pa_context_subscribe (
	context,
	static_cast<pa_subscription_mask_t> (
	    PA_SUBSCRIPTION_MASK_SERVER | PA_SUBSCRIPTION_MASK_SINK | PA_SUBSCRIPTION_MASK_SINK_INPUT
	),
	nullptr, nullptr
    ));
    release (pa_context_get_server_info (context, onServer, self));
    release (pa_context_get_sink_input_info_list (context, onStream, self));
}

void OutputSwitchMonitor::onEvent (
    pa_context* context, pa_subscription_event_type_t type, uint32_t index, void* userdata
) {
    auto* self = static_cast<OutputSwitchMonitor*> (userdata);
    const auto facility = type & PA_SUBSCRIPTION_EVENT_FACILITY_MASK;

    if (facility == PA_SUBSCRIPTION_EVENT_SERVER) {
	release (pa_context_get_server_info (context, onServer, self));
    } else if (facility == PA_SUBSCRIPTION_EVENT_SINK) {
	release (pa_context_get_sink_info_by_index (context, index, onSink, self));
    } else if (facility == PA_SUBSCRIPTION_EVENT_SINK_INPUT) {
	if ((type & PA_SUBSCRIPTION_EVENT_TYPE_MASK) == PA_SUBSCRIPTION_EVENT_REMOVE) {
	    self->m_levels.erase ("stream:" + std::to_string (index));
	    return;
	}

	release (pa_context_get_sink_input_info (context, index, onStream, self));
    }
}

void OutputSwitchMonitor::onServer (pa_context* context, const pa_server_info* info, void* userdata) {
    auto* self = static_cast<OutputSwitchMonitor*> (userdata);

    if (info == nullptr || info->default_sink_name == nullptr) {
	return;
    }

    self->defaultSink (info->default_sink_name);
    release (pa_context_get_sink_info_by_name (context, info->default_sink_name, onSink, self));
}

void OutputSwitchMonitor::onSink (pa_context*, const pa_sink_info* info, int last, void* userdata) {
    auto* self = static_cast<OutputSwitchMonitor*> (userdata);

    if (last != 0 || info == nullptr || self->m_defaultSink != info->name) {
	return;
    }

    self->level ("sink:" + self->m_defaultSink, info->volume, info->mute);
}

void OutputSwitchMonitor::onStream (pa_context*, const pa_sink_input_info* info, int last, void* userdata) {
    if (last != 0 || info == nullptr || info->proplist == nullptr) {
	return;
    }

    const char* processId = pa_proplist_gets (info->proplist, PA_PROP_APPLICATION_PROCESS_ID);

    if (processId == nullptr || std::to_string (getpid ()) != processId) {
	return;
    }

    static_cast<OutputSwitchMonitor*> (userdata)->level (
	"stream:" + std::to_string (info->index), info->volume, info->mute
    );
}
