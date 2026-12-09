#pragma once
#include "platform/renderer.h"
#include "platform/softcanvas.h"

namespace solitaire {

// Renderer whose drawing ops all target a SoftCanvas; concrete backends only
// implement info() and the two flushes.
class CanvasRenderer : public Renderer {
public:
    void fillRect(Rect r, Gray shade, Color accent = Color::None) override {
        uint8_t v = static_cast<uint8_t>(shade);
        if (info().color && accent == Color::Red)
            canvas_.fillRect(r, 0xF2, 0xC8, 0xC8);
        else
            canvas_.fillRect(r, v, v, v);
    }
    void drawText(Rect r, std::string_view text, const TextStyle& style) override {
        canvas_.drawText(r, text, style, info().color);
    }
    void fillRoundRect(Rect r, int radius, Gray shade, Color accent = Color::None) override {
        uint8_t red, green, blue;
        resolveColor(shade, accent, info().color, red, green, blue);
        canvas_.fillRoundRect(r, radius, red, green, blue);
    }
    void drawLine(Point a, Point b, int thicknessPx, Gray shade) override {
        canvas_.drawLine(a, b, thicknessPx, static_cast<uint8_t>(shade));
    }

    int textWidth(std::string_view text, const TextStyle& style) override {
        return canvas_.measureText(text, style.sizePx, style.bold, style.italic);
    }
    void strokePolyline(const float* xy, int points, float widthPx, Gray shade) override {
        for (int i = 0; i + 1 < points; ++i)
            canvas_.strokeSegment(xy[2 * i], xy[2 * i + 1], xy[2 * i + 2], xy[2 * i + 3], widthPx,
                                  static_cast<uint8_t>(shade));
        if (points == 1)
            canvas_.strokeSegment(xy[0], xy[1], xy[0], xy[1], widthPx, static_cast<uint8_t>(shade));
    }

    SoftCanvas& canvas() { return canvas_; }

protected:
    SoftCanvas canvas_;
};

}  // namespace solitaire
