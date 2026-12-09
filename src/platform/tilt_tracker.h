#pragma once
// Which way the reader is held, from raw accelerometer readings. Pure logic, host-tested.
//
// Poses use the rotation numbers of region_copy.h: 0 upright, 2 upside down, 1 landscape with the
// panel's right edge at the bottom, 3 landscape with its left edge at the bottom.
//
// The sensor reports the gravity vector in the panel's frame: y along the long side, x along the
// short side. On the Libra Colour, held upright, y reads about -1 g, and gravity along +x means the
// panel's LEFT edge is down (confirmed on the device: its x axis is mirrored relative to a
// right-handed frame). The sign of "upright" on y is learnt from the first clear portrait reading,
// taken to be the way the game started (Kobo's reader shows its screen that way); until then the
// Libra Colour's own sign is assumed. `swapLandscape` turns the two landscape poses round, in case
// another model's sensor is mounted the other way. Readings that are flat (|z| largest) or
// ambiguous (the larger of |x|, |y| under twice the smaller) are ignored.
#include <cstdlib>
#include <optional>

namespace solitaire {

class TiltTracker {
public:
    explicit TiltTracker(bool startedUpsideDown = false, bool swapLandscape = false)
        : startedUpsideDown_(startedUpsideDown), swapLandscape_(swapLandscape) {}

    // A new pose when the reading clearly shows one different from the last reported.
    std::optional<int> feed(int x, int y, int z) {
        const int ax = std::abs(x), ay = std::abs(y), az = std::abs(z);
        const int along = ax > ay ? ax : ay, across = ax > ay ? ay : ax;
        if (along == 0 || along < 2 * across || along < az) return std::nullopt;
        int pose;
        if (ay > ax) {
            if (!calibrated_) {
                calibrated_ = true;
                uprightNegative_ = (y < 0) != startedUpsideDown_;
            }
            pose = ((y < 0) == uprightNegative_) ? 0 : 2;
        } else {
            // Upright y negative (Libra Colour): x > 0 means the left edge is down.
            const bool rightEdgeDown = (x > 0) != uprightNegative_;
            pose = (rightEdgeDown != swapLandscape_) ? 1 : 3;
        }
        if (pose == last_) return std::nullopt;
        last_ = pose;
        return pose;
    }
    bool calibrated() const { return calibrated_; }

private:
    bool startedUpsideDown_;
    bool swapLandscape_;
    bool calibrated_ = false;
    bool uprightNegative_ = true;  // the Libra Colour's sensor, until a portrait reading says
    int last_ = -1;
};

}  // namespace solitaire
