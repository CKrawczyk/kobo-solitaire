#include "ui/icons.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace solitaire::ui {

namespace {
constexpr float kPi = 3.14159265f;

struct Pen {
    Renderer& r;
    float ox, oy, s, width;
    Gray shade;
    // One polyline, in 24x24 grid units.
    void line(std::initializer_list<float> grid) {
        std::vector<float> xy(grid);
        for (size_t i = 0; i < xy.size(); i += 2) {
            xy[i] = ox + xy[i] * s;
            xy[i + 1] = oy + xy[i + 1] * s;
        }
        r.strokePolyline(xy.data(), static_cast<int>(xy.size() / 2), width, shade);
    }
    // Arc around (cx, cy), from angle a0 to a1 (degrees, 0 = right, clockwise as y grows down).
    void arc(float cx, float cy, float radius, float a0, float a1) {
        const int n = std::max(8, static_cast<int>(std::fabs(a1 - a0) / 8));
        std::vector<float> xy;
        for (int i = 0; i <= n; ++i) {
            const float a = (a0 + (a1 - a0) * i / n) * kPi / 180;
            xy.push_back(ox + (cx + radius * std::cos(a)) * s);
            xy.push_back(oy + (cy + radius * std::sin(a)) * s);
        }
        r.strokePolyline(xy.data(), static_cast<int>(xy.size() / 2), width, shade);
    }
    void circle(float cx, float cy, float radius) { arc(cx, cy, radius, 0, 360); }
};
}  // namespace

void drawIcon(Renderer& r, Icon icon, Rect box, float strokePx, Gray shade) {
    const float size = static_cast<float>(std::min(box.w, box.h));
    Pen p{r, box.x + (box.w - size) / 2.0f, box.y + (box.h - size) / 2.0f, size / 24.0f, strokePx, shade};
    switch (icon) {
        case Icon::Exit:  // a door frame with an arrow leaving it
            p.line({10, 4, 5, 4, 5, 20, 10, 20});
            p.line({14, 8, 18, 12, 14, 16});
            p.line({18, 12, 9, 12});
            break;
        case Icon::New:
            p.line({12, 5, 12, 19});
            p.line({5, 12, 19, 12});
            break;
        case Icon::Undo:  // an arrow back, curving round
            p.line({9, 14, 4, 9, 9, 4});
            p.line({4, 9, 15, 9});
            p.arc(15, 14, 5, -90, 90);
            p.line({15, 19, 12, 19});
            break;
        case Icon::DrawOne:  // one card, with a 1 on it
            p.line({8, 3, 16, 3});
            p.arc(16, 5, 2, -90, 0);
            p.line({18, 5, 18, 19});
            p.arc(16, 19, 2, 0, 90);
            p.line({16, 21, 8, 21});
            p.arc(8, 19, 2, 90, 180);
            p.line({6, 19, 6, 5});
            p.arc(8, 5, 2, 180, 270);
            p.line({10.5f, 9.5f, 12.5f, 8, 12.5f, 16});
            break;
        case Icon::Finish:  // a tick
            p.line({5, 12.5f, 10, 17.5f, 19, 7});
            break;
        case Icon::Turn:  // most of a circle, with an arrowhead: turn round
            p.arc(12, 12, 8, -40, 230);
            p.line({3.0f, 5.9f, 6.9f, 5.9f, 6.9f, 9.8f});  // the arrowhead, at the arc's end
            break;
        case Icon::Settings:  // three sliders
            p.line({4, 6, 14, 6});
            p.line({18, 6, 20, 6});
            p.circle(16, 6, 2);
            p.line({4, 12, 8, 12});
            p.line({12, 12, 20, 12});
            p.circle(10, 12, 2);
            p.line({4, 18, 16, 18});
            p.circle(18, 18, 2);
            break;
    }
}

}  // namespace solitaire::ui
