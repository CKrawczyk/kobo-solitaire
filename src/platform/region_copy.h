#pragma once
// Screen rotation for a reader that's turned: the game draws on a "logical" canvas (portrait, or
// landscape for TriPeaks) and the panel is fixed. Pure functions, unit-tested on the host.
//
// Rotation r (0..3) says how the logical picture sits on the physical panel (pw x ph, portrait):
//   0  upright              physical = logical
//   1  landscape, the panel's right edge at the bottom   px = ly,          py = ph - 1 - lx
//   2  upside down                                       px = pw - 1 - lx, py = ph - 1 - ly
//   3  landscape, the panel's left edge at the bottom    px = pw - 1 - ly, py = lx
// Logical size is pw x ph for r = 0, 2 and ph x pw for r = 1, 3.
#include <cstdint>
#include <cstring>
#include <vector>

#include "platform/renderer.h"

namespace solitaire {

inline Point logicalToPhysical(Point l, int rot, int pw, int ph) {
    switch (rot & 3) {
        case 1: return {l.y, ph - 1 - l.x};
        case 2: return {pw - 1 - l.x, ph - 1 - l.y};
        case 3: return {pw - 1 - l.y, l.x};
        default: return l;
    }
}

inline Point physicalToLogical(Point p, int rot, int pw, int ph) {
    switch (rot & 3) {
        case 1: return {ph - 1 - p.y, p.x};
        case 2: return {pw - 1 - p.x, ph - 1 - p.y};
        case 3: return {p.y, pw - 1 - p.x};
        default: return p;
    }
}

// Copies rect `r` of the logical canvas (cw x ch) for the panel: returns its pixels (rows of 4-byte
// pixels) in panel orientation and changes `r` to where they go on the panel.
inline std::vector<unsigned char> copyRegion(const uint8_t* canvas, int cw, int ch, Rect& r, int rot) {
    rot &= 3;
    const int pw = (rot & 1) ? ch : cw, ph = (rot & 1) ? cw : ch;  // panel size
    std::vector<unsigned char> sub(static_cast<size_t>(r.w) * r.h * 4);
    if (rot == 0) {
        for (int y = 0; y < r.h; ++y)
            std::memcpy(sub.data() + static_cast<size_t>(y) * r.w * 4,
                        canvas + ((static_cast<size_t>(r.y + y) * cw) + r.x) * 4, static_cast<size_t>(r.w) * 4);
        return sub;
    }
    // The rect's corners on the panel give the panel rect.
    Point a = logicalToPhysical({r.x, r.y}, rot, pw, ph);
    Point b = logicalToPhysical({r.x + r.w - 1, r.y + r.h - 1}, rot, pw, ph);
    Rect out{a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, 0, 0};
    out.w = (a.x > b.x ? a.x : b.x) - out.x + 1;
    out.h = (a.y > b.y ? a.y : b.y) - out.y + 1;
    for (int y = 0; y < out.h; ++y)
        for (int x = 0; x < out.w; ++x) {
            Point l = physicalToLogical({out.x + x, out.y + y}, rot, pw, ph);
            std::memcpy(sub.data() + (static_cast<size_t>(y) * out.w + x) * 4,
                        canvas + (static_cast<size_t>(l.y) * cw + l.x) * 4, 4);
        }
    r = out;
    return sub;
}

// Back-compatible form: upright or upside down.
inline std::vector<unsigned char> copyRegion(const uint8_t* canvas, int cw, int ch, Rect& r, bool flipped) {
    return copyRegion(canvas, cw, ch, r, flipped ? 2 : 0);
}

}  // namespace solitaire
