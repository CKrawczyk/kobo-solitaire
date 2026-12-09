#include "platform/kobo/frontlight.h"

#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <vector>

#include "platform/ini_read.h"
#include "platform/log.h"
#include <sstream>

namespace solitaire {

namespace {
int readInt(const std::string& path) {
    std::ifstream f(path);
    int v = -1;
    if (!(f >> v)) return -1;
    return v;
}
}  // namespace

bool Frontlight::open(const std::string& confPath) {
    const std::string root = "/sys/class/backlight/";
    DIR* d = opendir(root.c_str());
    if (!d) return false;
    std::vector<std::string> names;
    while (dirent* e = readdir(d))
        if (e->d_name[0] != '.') names.push_back(e->d_name);
    closedir(d);
    // Prefer Kobo's usual white-light device; skip the warmth mixer.
    std::string pick;
    for (const auto& n : names)
        if (n == "mxc_msp430.0") pick = n;
    for (const auto& n : names)
        if (pick.empty() && n.find("lm3630a") == std::string::npos &&
            readInt(root + n + "/max_brightness") > 0)
            pick = n;
    if (verbose())
        for (const auto& n : names)
            std::fprintf(stderr, "frontlight: %s brightness=%d max=%d\n", n.c_str(),
                         readInt(root + n + "/brightness"), readInt(root + n + "/max_brightness"));
    if (pick.empty()) return false;
    dir_ = root + pick + "/";
    max_ = readInt(dir_ + "max_brightness");
    if (max_ <= 0) max_ = 100;
    const int sysfs = readInt(dir_ + "brightness");
    const int actual = readInt(dir_ + "actual_brightness");
    // Kobo's reader doesn't always set the light through these files, so what they read back can be
    // stale (0 after a restart, say). Its own setting is what it shows on its brightness slider, so
    // that is the level to put back, when it can be read.
    int kobo = -1;
    std::string state;
    {
        std::ifstream in(confPath, std::ios::binary);
        if (in) {
            std::stringstream buf;
            buf << in.rdbuf();
            const std::string level = iniValue(buf.str(), "PowerOptions", "FrontLightLevel");
            state = iniValue(buf.str(), "PowerOptions", "FrontLightState");
            if (!level.empty() && level.find_first_not_of("0123456789") == std::string::npos &&
                level.size() <= 3)
                kobo = std::stoi(level);
        }
    }
    if (kobo > 100) kobo = -1;
    if (kobo >= 0 && state != "false")
        original_ = (kobo * max_ + 50) / 100;
    else
        original_ = actual >= 0 ? actual : sysfs;
    if (verbose())
        std::fprintf(stderr,
                     "frontlight: using %s, max %d; brightness=%d actual=%d Kobo level=%d state=%s -> %d\n",
                     pick.c_str(), max_, sysfs, actual, kobo, state.c_str(), original_);
    return true;
}

int Frontlight::percent() const {
    if (dir_.empty()) return -1;
    const int v = readInt(dir_ + "brightness");
    return v < 0 ? -1 : (v * 100 + max_ / 2) / max_;
}

bool Frontlight::setPercent(int p) {
    if (dir_.empty()) return false;
    p = p < 0 ? 0 : p > 100 ? 100 : p;
    std::ofstream f(dir_ + "brightness");
    f << (p * max_ + 50) / 100;
    f.close();
    if (!f) {
        std::fprintf(stderr, "frontlight: could not set %s\n", (dir_ + "brightness").c_str());
        return false;
    }
    changed_ = true;
    return true;
}

void Frontlight::restore() {
    if (!changed_ || original_ < 0) return;
    std::ofstream f(dir_ + "brightness");
    f << original_;
}

}  // namespace solitaire
