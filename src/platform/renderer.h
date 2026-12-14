#pragma once
#include <cstdint>
#include <string_view>

namespace solitaire {

struct Point {
    int x = 0, y = 0;
};

struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    bool contains(Point p) const {
        return p.x >= x && p.x < x + w && p.y >= y && p.y < y + h;
    }
    // Smallest rect covering both (treats empty rects as identity).
    Rect unite(const Rect& o) const;
};

// Grayscale-first palette (Constitution II). Values are 0=black..255=white;
// backends may quantize to the device's gray levels.
enum class Gray : uint8_t {
    Black = 0x00,
    Dark = 0x55,
    Mid = 0xAA,
    Light = 0xD8,
    Lighter = 0xEE,
    White = 0xFF,
};

// Accent color: optional, meaning must never be encoded in color alone (FR-014). Blue/Green/Red/
// Navy/Crimson/Cyan are the mine-count digit colors 1/2/3/4/5/6 respectively (digits 7 and 8 use
// the Gray shade axis instead -- see specs/002-fix-menu-exit-colors/research.md #5).
enum class Color : uint8_t { None, Red, Blue, Green, Navy, Crimson, Cyan };

struct TextStyle {
    int sizePx = 24;
    bool bold = false;
    Gray shade = Gray::Black;
    Color accent = Color::None;
    enum class Align { Left, Center, Right } align = Align::Center;
    // Draw upside down: laid out as usual in the rect, then turned 180 degrees about its centre
    // (bottom halves of playing cards).
    bool rotate180 = false;
    bool italic = false;
};

struct DisplayInfo {
    int width = 0, height = 0, dpi = 0;
    bool color = false;
};

// See docs/contracts/platform-abstraction.md. The UI layer uses only this
// interface; core uses nothing from platform.
class Renderer {
public:
    virtual ~Renderer() = default;
    virtual DisplayInfo info() const = 0;

    virtual void fillRect(Rect r, Gray shade, Color accent = Color::None) = 0;
    virtual void drawText(Rect r, std::string_view text, const TextStyle& style) = 0;
    virtual void drawLine(Point a, Point b, int thicknessPx, Gray shade) = 0;
    // Width in pixels of `text` drawn in `style` (for wrapping). Rough estimate by default.
    virtual int textWidth(std::string_view text, const TextStyle& style) {
        return static_cast<int>(text.size()) * style.sizePx / 2;
    }
    // Anti-aliased polyline through `points` (x, y pairs), round ends (icons). Backends without a
    // canvas draw nothing.
    virtual void strokePolyline(const float* xy, int points, float widthPx, Gray shade) {
        (void)xy; (void)points; (void)widthPx; (void)shade;
    }
    // Rounded rectangle (cards). Backends without a canvas fall back to a plain rectangle.
    virtual void fillRoundRect(Rect r, int radius, Gray shade, Color accent = Color::None) {
        (void)radius;
        fillRect(r, shade, accent);
    }

    // E-ink refresh discipline (FR-016): partial is fast and may ghost; full
    // flashes and clears ghosting. Ghosting policy (auto-promotion after N
    // partials) lives in the device backend, not in UI code.
    virtual void flushPartial(Rect r) = 0;
    virtual void flushFull() = 0;
    // A partial refresh of the status line (clock, battery, brightness): small and frequent, so
    // it doesn't count towards the full refresh that clears ghosting (setGhostingInterval).
    virtual void flushStatus(Rect r) { flushPartial(r); }
    // The cleanest refresh, for the start of a new game: the screen flashed to white first, then
    // the picture with a second flash, clearing the last trace of what was there before.
    virtual void flushClean() { flushFull(); }

    // User-tunable ghosting policy (Settings screen): n <= 0 disables
    // auto-promotion. No-op on backends without a ghosting concept (e.g.
    // the desktop simulator).
    virtual void setGhostingInterval(int /*n*/) {}
};

inline Rect Rect::unite(const Rect& o) const {
    if (w <= 0 || h <= 0) return o;
    if (o.w <= 0 || o.h <= 0) return *this;
    int x0 = x < o.x ? x : o.x;
    int y0 = y < o.y ? y : o.y;
    int x1 = (x + w > o.x + o.w) ? x + w : o.x + o.w;
    int y1 = (y + h > o.y + o.h) ? y + h : o.y + o.h;
    return {x0, y0, x1 - x0, y1 - y0};
}

}  // namespace solitaire
