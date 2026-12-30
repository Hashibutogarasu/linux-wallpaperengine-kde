#pragma once

#include <chrono>
#include <cstdint>
#include <map>
#include <string>

#include <pulse/pulseaudio.h>

namespace WallpaperEngine::Audio::Drivers {
class OutputSwitchMonitor {
public:
    OutputSwitchMonitor ();
    ~OutputSwitchMonitor ();

    OutputSwitchMonitor (const OutputSwitchMonitor&) = delete;
    OutputSwitchMonitor& operator= (const OutputSwitchMonitor&) = delete;

    void update ();

    [[nodiscard]] bool held () const { return this->m_held; }

private:
    void connect ();
    void disconnect ();
    void defaultSink (const std::string& name);
    void level (const std::string& target, const pa_cvolume& volume, int mute);

    static void onState (pa_context* context, void* userdata);
    static void onEvent (pa_context* context, pa_subscription_event_type_t type, uint32_t index, void* userdata);
    static void onServer (pa_context* context, const pa_server_info* info, void* userdata);
    static void onSink (pa_context* context, const pa_sink_info* info, int last, void* userdata);
    static void onStream (pa_context* context, const pa_sink_input_info* info, int last, void* userdata);

    pa_mainloop* m_loop = nullptr;
    pa_context* m_context = nullptr;
    std::string m_defaultSink;
    std::map<std::string, uint64_t> m_levels;
    std::chrono::steady_clock::time_point m_switchedAt {};
    std::chrono::steady_clock::time_point m_retryAt {};
    bool m_held = false;
};
}
