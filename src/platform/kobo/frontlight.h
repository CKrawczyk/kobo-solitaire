#pragma once
#include <string>

namespace solitaire {

// The reader's frontlight brightness, through sysfs (/sys/class/backlight/<name>/brightness, the
// same files Kobo's reader and KOReader use; on the Libra Colour and Libra 2: mxc_msp430.0, 0-100).
// The warmth mixer (lm3630a_led "color") is left alone. The level found at start is put back by
// restore(), so Kobo's reader, which keeps its own setting, still agrees with the light.
class Frontlight {
public:
    // false: no frontlight found. The level to put back is Kobo's own setting (FrontLightLevel in
    // [PowerOptions] of its settings file), read only, or the light's current level if that's missing.
    bool open(const std::string& confPath = "/mnt/onboard/.kobo/Kobo/Kobo eReader.conf");
    int percent() const;       // 0..100, or -1 if none
    int originalPercent() const { return original_ < 0 ? -1 : (original_ * 100 + max_ / 2) / max_; }
    bool setPercent(int p);    // clamped to 0..100
    void restore();            // back to the level found by open(), if it was changed
    bool available() const { return !dir_.empty(); }

private:
    std::string dir_;          // e.g. /sys/class/backlight/mxc_msp430.0/
    int max_ = 100;
    int original_ = -1;        // raw value at open()
    bool changed_ = false;
};

}  // namespace solitaire
