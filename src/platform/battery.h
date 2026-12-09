#pragma once
// Battery level from Linux sysfs (/sys/class/power_supply/<name>/{type,capacity,status}); on the
// Libra Colour that's the bd71827 charger's battery. No battery found (a desktop): percent -1.
// SOLITAIRE_FAKE_BATTERY=<percent> stands in for one (screenshots).
#include <cstdlib>
#include <dirent.h>
#include <fstream>
#include <string>

namespace solitaire {

struct BatteryStatus {
    int percent = -1;  // -1: unknown
    bool charging = false;
};

inline BatteryStatus readBattery() {
    BatteryStatus b;
    if (const char* fake = std::getenv("SOLITAIRE_FAKE_BATTERY"); fake && *fake) {
        b.percent = std::atoi(fake);
        return b;
    }
    const std::string root = "/sys/class/power_supply/";
    DIR* d = opendir(root.c_str());
    if (!d) return b;
    while (dirent* e = readdir(d)) {
        if (e->d_name[0] == '.') continue;
        const std::string dir = root + e->d_name + "/";
        std::ifstream type(dir + "type");
        std::string t;
        if (!(type >> t) || t != "Battery") continue;
        std::ifstream cap(dir + "capacity");
        int p = -1;
        if (!(cap >> p)) continue;
        b.percent = p < 0 ? 0 : p > 100 ? 100 : p;
        std::ifstream st(dir + "status");
        std::string s;
        if (st >> s) b.charging = s == "Charging" || s == "Full";
        break;
    }
    closedir(d);
    return b;
}

}  // namespace solitaire
