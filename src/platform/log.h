#pragma once
// Logging policy: problems always go to stderr (crash.log on the device); everything else (device
// details, taps, the tilt sensor) only with SOLITAIRE_DEBUG=1 (or the older SOLITAIRE_TOUCH_DEBUG=1).
#include <cstdlib>
#include <initializer_list>

namespace solitaire {

inline bool verbose() {
    static const bool on = [] {
        for (const char* name : {"SOLITAIRE_DEBUG", "SOLITAIRE_TOUCH_DEBUG"}) {
            const char* v = std::getenv(name);
            if (v && *v && *v != '0') return true;
        }
        return false;
    }();
    return on;
}

}  // namespace solitaire
