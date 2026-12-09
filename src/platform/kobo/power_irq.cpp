#include "platform/kobo/power_irq.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <sstream>

namespace solitaire {

namespace {
std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

bool looksLikePowerKey(const std::string& name) {
    const std::string n = lower(name);
    for (const char* k : {"pwrkey", "pwr_key", "pwr-key", "power-key", "power_key", "powerkey",
                          "power key", "pwron"})
        if (n.find(k) != std::string::npos) return true;
    return false;
}
}  // namespace

PowerIrqScan scanPowerIrqs(const std::string& text) {
    PowerIrqScan out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        // "  45:        12          3   mt-eint  11 Edge      bd71828-pwrkey"
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;  // header line ("CPU0 CPU1 ...")
        std::istringstream fields(line.substr(colon + 1));
        long long sum = 0;
        bool sawCount = false;
        std::string tok, rest;
        while (fields >> tok) {
            bool numeric = !tok.empty() && std::all_of(tok.begin(), tok.end(), [](unsigned char c) { return std::isdigit(c); });
            if (!numeric) {
                std::getline(fields, rest);
                rest = tok + rest;
                break;
            }
            sum += std::stoll(tok);
            sawCount = true;
        }
        if (!sawCount || !looksLikePowerKey(rest)) continue;
        out.count = (out.count < 0 ? 0 : out.count) + sum;
        out.lines.push_back(line);
    }
    return out;
}

std::string readProcInterrupts() {
    FILE* f = std::fopen("/proc/interrupts", "r");
    if (!f) return {};
    std::string text;
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
    std::fclose(f);
    return text;
}

}  // namespace solitaire
