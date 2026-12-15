#pragma once
// A power measurement log for testing (SOLITAIRE_POWER_TEST=1 in start.sh): every so often, one CSV
// line with what wakes the processor (interrupts per second from the tilt sensor, touch panel,
// timers and Wi-Fi), how much of the time it spent in its deepest idle state ("dpidle" on the Libra
// Colour), and the battery's current draw. Reads /proc and /sys only.
#include <chrono>
#include <cstdio>
#include <map>
#include <string>

namespace solitaire {

class PowerProbe {
public:
    explicit PowerProbe(const std::string& path);
    ~PowerProbe();
    bool ok() const { return out_ != nullptr; }
    // Write one line; `phase` and `note` describe what the game is doing (e.g. the sensor setting).
    void sample(const std::string& phase, const std::string& note);
    // The tilt sensor's sysfs directory (for its enable and delay columns), if there is one.
    void setSensorDir(const std::string& dir) { sensorDir_ = dir; }

private:
    struct Counts {
        std::map<std::string, long long> irq;  // by name (last column of /proc/interrupts)
        long long irqTotal = 0;
        long long deepIdleUs = 0;               // time in the deepest cpuidle state
        std::chrono::steady_clock::time_point at;
    };
    Counts read() const;

    std::FILE* out_ = nullptr;
    Counts last_{};
    bool haveLast_ = false;
    std::string deepState_;  // e.g. /sys/devices/system/cpu/cpu0/cpuidle/state3
    std::string deepName_;
    std::string sensorDir_;
};

}  // namespace solitaire
