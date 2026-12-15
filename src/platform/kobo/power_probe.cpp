#include "platform/kobo/power_probe.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <sstream>

namespace solitaire {

namespace {
std::string readLine(const std::string& path) {
    std::ifstream in(path);
    std::string s;
    std::getline(in, s);
    return s;
}
long long readNumber(const std::string& path) {
    const std::string s = readLine(path);
    return s.empty() ? 0 : std::atoll(s.c_str());
}
// Interrupt counts worth a column of their own (names as /proc/interrupts shows them).
const char* const kNamed[] = {"kx122", "elan_ktf", "arch_timer", "mtk_timer", "wlan0", "hwtcon", "i2c-mt65xx"};
}  // namespace

PowerProbe::PowerProbe(const std::string& path) {
    // The deepest idle state the processor has (the highest numbered).
    for (int i = 0; i < 10; ++i) {
        const std::string s = "/sys/devices/system/cpu/cpu0/cpuidle/state" + std::to_string(i);
        const std::string name = readLine(s + "/name");
        if (name.empty()) break;
        deepState_ = s;
        deepName_ = name;
    }
    out_ = std::fopen(path.c_str(), "a");
    if (!out_) return;
    std::fprintf(out_, "time,phase,note,seconds");
    for (const char* n : kNamed) std::fprintf(out_, ",%s_per_s", n);
    std::fprintf(out_, ",all_irq_per_s,deep_idle_pct(%s),current_now_uA,current_avg_uA,capacity_pct,"
                       "voltage_uV,sensor_enable,sensor_delay\n",
                 deepName_.c_str());
    std::fflush(out_);
}

PowerProbe::~PowerProbe() {
    if (out_) std::fclose(out_);
}

PowerProbe::Counts PowerProbe::read() const {
    Counts c;
    c.at = std::chrono::steady_clock::now();
    std::ifstream in("/proc/interrupts");
    std::string line;
    std::getline(in, line);  // header: CPU0 ...
    while (std::getline(in, line)) {
        std::istringstream ls(line);
        std::string label;
        ls >> label;
        if (label.empty() || !std::isdigit(static_cast<unsigned char>(label[0]))) continue;  // IPIs, Err
        long long sum = 0;
        std::string word;
        // Counts (one per CPU) come first, then the controller, number, type and name.
        while (ls >> word && std::isdigit(static_cast<unsigned char>(word[0]))) sum += std::atoll(word.c_str());
        std::string name = word;
        while (ls >> word) name = word;  // the last word is the name
        c.irqTotal += sum;
        c.irq[name] += sum;
    }
    if (!deepState_.empty()) c.deepIdleUs = readNumber(deepState_ + "/time");
    return c;
}

void PowerProbe::sample(const std::string& phase, const std::string& note) {
    if (!out_) return;
    const Counts now = read();
    if (!haveLast_) {
        last_ = now;
        haveLast_ = true;
        return;  // rates need two readings
    }
    const double secs = std::chrono::duration<double>(now.at - last_.at).count();
    if (secs <= 0) return;
    char stamp[32];
    std::time_t t = std::time(nullptr);
    std::strftime(stamp, sizeof stamp, "%H:%M:%S", std::localtime(&t));
    std::fprintf(out_, "%s,%s,%s,%.1f", stamp, phase.c_str(), note.c_str(), secs);
    for (const char* n : kNamed) {
        auto count = [&](const Counts& c) {
            auto it = c.irq.find(n);
            return it == c.irq.end() ? 0LL : it->second;
        };
        const long long d = count(now) - count(last_);
        std::fprintf(out_, ",%.1f", d / secs);
    }
    std::fprintf(out_, ",%.1f,%.1f", (now.irqTotal - last_.irqTotal) / secs,
                 100.0 * (now.deepIdleUs - last_.deepIdleUs) / (secs * 1e6));
    const std::string bat = "/sys/class/power_supply/bd71827_bat/";
    std::fprintf(out_, ",%lld,%lld,%lld,%lld", readNumber(bat + "current_now"), readNumber(bat + "current_avg"),
                 readNumber(bat + "capacity"), readNumber(bat + "voltage_now"));
    std::fprintf(out_, ",%s,%s\n", sensorDir_.empty() ? "" : readLine(sensorDir_ + "enable").c_str(),
                 sensorDir_.empty() ? "" : readLine(sensorDir_ + "delay").c_str());
    std::fflush(out_);
    last_ = now;
}

}  // namespace solitaire
