#include "platform/kobo/frontlight.h"

#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <vector>

#include "platform/log.h"

namespace solitaire {

namespace {
int readInt(const std::string& path) {
    std::ifstream f(path);
    int v = -1;
    if (!(f >> v)) return -1;
    return v;
}
}  // namespace

bool Frontlight::open() {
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
    original_ = readInt(dir_ + "brightness");
    if (verbose()) std::fprintf(stderr, "frontlight: using %s (%d of %d)\n", pick.c_str(), original_, max_);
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
