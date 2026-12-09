#include "doctest/doctest.h"

#include "platform/region_copy.h"

using solitaire::copyRegion;
using solitaire::Rect;

namespace {
// A 6 x 4 canvas whose pixel (x, y) holds the bytes {x, y, 7, 9}.
std::vector<uint8_t> canvas() {
    std::vector<uint8_t> c(6 * 4 * 4);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 6; ++x) {
            uint8_t* p = &c[(static_cast<size_t>(y) * 6 + x) * 4];
            p[0] = static_cast<uint8_t>(x); p[1] = static_cast<uint8_t>(y); p[2] = 7; p[3] = 9;
        }
    return c;
}
}  // namespace

TEST_CASE("region copy: straight") {
    auto c = canvas();
    Rect r{1, 2, 3, 2};
    auto sub = copyRegion(c.data(), 6, 4, r, false);
    CHECK(r.x == 1); CHECK(r.y == 2);
    CHECK(sub[0] == 1); CHECK(sub[1] == 2);                    // first pixel: (1,2)
    CHECK(sub[(1 * 3 + 2) * 4] == 3); CHECK(sub[(1 * 3 + 2) * 4 + 1] == 3);  // last: (3,3)
}

TEST_CASE("region copy: turned 180 degrees lands in the opposite corner, reversed") {
    auto c = canvas();
    Rect r{1, 2, 3, 2};  // x 1..3, y 2..3
    auto sub = copyRegion(c.data(), 6, 4, r, true);
    CHECK(r.x == 2); CHECK(r.y == 0);  // 6-1-3, 4-2-2
    // On the turned panel, the region's first pixel is what was its last: (3,3).
    CHECK(sub[0] == 3); CHECK(sub[1] == 3);
    CHECK(sub[2] == 7); CHECK(sub[3] == 9);
    // ...and its last pixel was the first: (1,2).
    CHECK(sub[(1 * 3 + 2) * 4] == 1); CHECK(sub[(1 * 3 + 2) * 4 + 1] == 2);
    // Every pixel (px, py) of the panel shows canvas pixel (5 - X, 3 - Y).
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 3; ++x) {
            const uint8_t* p = &sub[(static_cast<size_t>(y) * 3 + x) * 4];
            CHECK(p[0] == 5 - (r.x + x));
            CHECK(p[1] == 3 - (r.y + y));
        }
}

TEST_CASE("rotation: physical and logical coordinates are inverses, and corners land right") {
    const int pw = 6, ph = 4;
    for (int rot = 0; rot < 4; ++rot) {
        const int lw = (rot & 1) ? ph : pw, lh = (rot & 1) ? pw : ph;
        for (int y = 0; y < lh; ++y)
            for (int x = 0; x < lw; ++x) {
                solitaire::Point p = solitaire::logicalToPhysical({x, y}, rot, pw, ph);
                CHECK(p.x >= 0); CHECK(p.x < pw); CHECK(p.y >= 0); CHECK(p.y < ph);
                solitaire::Point back = solitaire::physicalToLogical(p, rot, pw, ph);
                CHECK(back.x == x); CHECK(back.y == y);
            }
    }
    // Rotation 1 (the panel's right edge at the bottom): the logical top-left corner is the
    // panel's bottom-left corner.
    CHECK(solitaire::logicalToPhysical({0, 0}, 1, pw, ph).x == 0);
    CHECK(solitaire::logicalToPhysical({0, 0}, 1, pw, ph).y == ph - 1);
    // ...and the logical bottom edge runs along the panel's right edge.
    CHECK(solitaire::logicalToPhysical({2, pw - 1}, 1, pw, ph).x == pw - 1);
}

TEST_CASE("rotation: copied pixels land where logicalToPhysical says") {
    // Logical landscape canvas 4 x 6 (panel 6 x 4 turned), pixel (x, y) = {x, y, 7, 9}.
    const int lw = 4, lh = 6;
    std::vector<uint8_t> c(static_cast<size_t>(lw) * lh * 4);
    for (int y = 0; y < lh; ++y)
        for (int x = 0; x < lw; ++x) {
            uint8_t* p = &c[(static_cast<size_t>(y) * lw + x) * 4];
            p[0] = static_cast<uint8_t>(x); p[1] = static_cast<uint8_t>(y); p[2] = 7; p[3] = 9;
        }
    for (int rot : {1, 3}) {
        Rect r{1, 2, 2, 3};
        auto sub = copyRegion(c.data(), lw, lh, r, rot);
        CHECK(r.w == 3); CHECK(r.h == 2);
        const int pw = lh, ph = lw;
        for (int y = 0; y < r.h; ++y)
            for (int x = 0; x < r.w; ++x) {
                const uint8_t* p = &sub[(static_cast<size_t>(y) * r.w + x) * 4];
                solitaire::Point phys = solitaire::logicalToPhysical({p[0], p[1]}, rot, pw, ph);
                CHECK(phys.x == r.x + x);
                CHECK(phys.y == r.y + y);
                CHECK(p[0] >= 1); CHECK(p[0] <= 2); CHECK(p[1] >= 2); CHECK(p[1] <= 4);
            }
    }
}
