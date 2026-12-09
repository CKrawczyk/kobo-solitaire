#include "platform/softcanvas.h"

#include <cstdio>
#include <algorithm>
#include <cmath>
#include <cstring>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb/stb_truetype.h"

namespace solitaire {

struct SoftCanvas::FontData {
    std::vector<uint8_t> bytes;
    stbtt_fontinfo info{};
    int ascent = 0, descent = 0, lineGap = 0;
    float capFrac = 0;     // capital height / (ascent - descent)
    float sizeFactor = 1;  // main faces: drawn this much larger so capitals match the fallback's
    float scale(int sizePx) const {
        return stbtt_ScaleForPixelHeight(&info, static_cast<float>(sizePx)) * sizeFactor;
    }
};

// Maps the accent to RGB on color displays; falls back to the gray shade
// otherwise so no meaning is ever lost without color (FR-014).
void resolveColor(Gray shade, Color accent, bool colorDisplay, uint8_t& r, uint8_t& g,
                  uint8_t& b) {
    r = g = b = static_cast<uint8_t>(shade);
    if (!colorDisplay) return;
    switch (accent) {
        case Color::Red:     r = 0xB4; g = 0x20; b = 0x20; break;  // mine-count 3
        case Color::Blue:    r = 0x10; g = 0x30; b = 0xC0; break;  // mine-count 1
        case Color::Green:   r = 0x12; g = 0x7A; b = 0x12; break;  // mine-count 2
        case Color::Navy:    r = 0x0A; g = 0x18; b = 0x68; break;  // mine-count 4 ("deep blue")
        case Color::Crimson: r = 0x8B; g = 0x0A; b = 0x2A; break;  // mine-count 5 ("cherry red")
        case Color::Cyan:    r = 0x0A; g = 0x7A; b = 0x82; break;  // mine-count 6
        case Color::None:    break;  // keep the grayscale shade already set above
    }
}

namespace {

// Decodes one UTF-8 codepoint; ASCII fast-path, everything else best-effort.
int nextCodepoint(std::string_view s, size_t& i) {
    uint8_t c = static_cast<uint8_t>(s[i]);
    if (c < 0x80) { ++i; return c; }
    int len = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : 2;
    int cp = c & (0x3F >> len);
    for (int k = 1; k < len && i + k < s.size(); ++k)
        cp = (cp << 6) | (static_cast<uint8_t>(s[i + k]) & 0x3F);
    i += len;
    return cp;
}

std::shared_ptr<SoftCanvas::FontData> loadFont(const std::string& path) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return nullptr;
    auto fd = std::make_shared<SoftCanvas::FontData>();
    std::fseek(f, 0, SEEK_END);
    long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (size <= 0) { std::fclose(f); return nullptr; }
    fd->bytes.resize(static_cast<size_t>(size));
    size_t got = std::fread(fd->bytes.data(), 1, fd->bytes.size(), f);
    std::fclose(f);
    if (got != fd->bytes.size()) return nullptr;
    if (!stbtt_InitFont(&fd->info, fd->bytes.data(),
                        stbtt_GetFontOffsetForIndex(fd->bytes.data(), 0)))
        return nullptr;
    stbtt_GetFontVMetrics(&fd->info, &fd->ascent, &fd->descent, &fd->lineGap);
    int x0, y0, x1, y1;
    if (stbtt_GetCodepointBox(&fd->info, 'H', &x0, &y0, &x1, &y1) && fd->ascent > fd->descent)
        fd->capFrac = static_cast<float>(y1) / static_cast<float>(fd->ascent - fd->descent);
    return fd;
}

}  // namespace

bool SoftCanvas::init(int width, int height, const std::string& fontPath,
                      const std::string& boldFontPath) {
    w_ = width;
    h_ = height;
    px_.assign(static_cast<size_t>(w_) * h_ * 4, 0xFF);
    font_ = loadFont(fontPath);
    fontBold_ = loadFont(boldFontPath);
    if (!fontBold_) fontBold_ = font_;
    const auto slash = fontPath.find_last_of('/');
    const std::string dir = slash == std::string::npos ? "." : fontPath.substr(0, slash);
    serif_[Regular] = loadFont(dir + "/Literata-Regular.ttf");
    serif_[Bold] = loadFont(dir + "/Literata-Bold.ttf");
    serif_[Italic] = loadFont(dir + "/Literata-Italic.ttf");
    // A size means the same height of capitals in either family (Literata's line is taller).
    for (auto& f : serif_)
        if (f && f->capFrac > 0 && font_->capFrac > 0) f->sizeFactor = font_->capFrac / f->capFrac;
    return w_ > 0 && h_ > 0 && font_ != nullptr;
}

void SoftCanvas::fillRect(Rect r, uint8_t red, uint8_t green, uint8_t blue) {
    int x0 = r.x < 0 ? 0 : r.x;
    int y0 = r.y < 0 ? 0 : r.y;
    int x1 = r.x + r.w > w_ ? w_ : r.x + r.w;
    int y1 = r.y + r.h > h_ ? h_ : r.y + r.h;
    for (int y = y0; y < y1; ++y) {
        uint8_t* p = px_.data() + (static_cast<size_t>(y) * w_ + x0) * 4;
        for (int x = x0; x < x1; ++x) {
            p[0] = red; p[1] = green; p[2] = blue; p[3] = 0xFF;
            p += 4;
        }
    }
}

void SoftCanvas::fillRoundRect(Rect r, int radius, uint8_t red, uint8_t green, uint8_t blue) {
    if (r.w <= 0 || r.h <= 0) return;
    if (radius * 2 > r.w) radius = r.w / 2;
    if (radius * 2 > r.h) radius = r.h / 2;
    if (radius <= 0) { fillRect(r, red, green, blue); return; }
    // Straight parts.
    fillRect({r.x + radius, r.y, r.w - 2 * radius, r.h}, red, green, blue);
    fillRect({r.x, r.y + radius, radius, r.h - 2 * radius}, red, green, blue);
    fillRect({r.x + r.w - radius, r.y + radius, radius, r.h - 2 * radius}, red, green, blue);
    // Corners: 4x4 supersampled coverage of a quarter circle, blended.
    const float rad = static_cast<float>(radius);
    for (int corner = 0; corner < 4; ++corner) {
        const int cx0 = (corner & 1) ? r.x + r.w - radius : r.x;  // corner box origin
        const int cy0 = (corner & 2) ? r.y + r.h - radius : r.y;
        const float ccx = (corner & 1) ? static_cast<float>(cx0) : static_cast<float>(cx0 + radius);
        const float ccy = (corner & 2) ? static_cast<float>(cy0) : static_cast<float>(cy0 + radius);
        for (int y = cy0; y < cy0 + radius; ++y) {
            if (y < 0 || y >= h_) continue;
            for (int x = cx0; x < cx0 + radius; ++x) {
                if (x < 0 || x >= w_) continue;
                int hits = 0;
                for (int sy = 0; sy < 4; ++sy)
                    for (int sx = 0; sx < 4; ++sx) {
                        float px = static_cast<float>(x) + (static_cast<float>(sx) + 0.5f) / 4.0f - ccx;
                        float py = static_cast<float>(y) + (static_cast<float>(sy) + 0.5f) / 4.0f - ccy;
                        if (px * px + py * py <= rad * rad) ++hits;
                    }
                if (!hits) continue;
                uint8_t* p = px_.data() + (static_cast<size_t>(y) * w_ + x) * 4;
                const int a = hits * 255 / 16;
                p[0] = static_cast<uint8_t>((red * a + p[0] * (255 - a)) / 255);
                p[1] = static_cast<uint8_t>((green * a + p[1] * (255 - a)) / 255);
                p[2] = static_cast<uint8_t>((blue * a + p[2] * (255 - a)) / 255);
                p[3] = 0xFF;
            }
        }
    }
}

void SoftCanvas::drawLine(Point a, Point b, int thicknessPx, uint8_t gray) {
    // Grid rendering only needs axis-aligned lines; centered on the segment.
    int t = thicknessPx < 1 ? 1 : thicknessPx;
    Rect r;
    if (a.y == b.y) {
        int x0 = a.x < b.x ? a.x : b.x;
        int x1 = a.x < b.x ? b.x : a.x;
        r = {x0, a.y - t / 2, x1 - x0, t};
    } else {
        int y0 = a.y < b.y ? a.y : b.y;
        int y1 = a.y < b.y ? b.y : a.y;
        r = {a.x - t / 2, y0, t, y1 - y0};
    }
    fillRect(r, gray, gray, gray);
}

void SoftCanvas::strokeSegment(float x0, float y0, float x1, float y1, float widthPx, uint8_t gray) {
    const float half = widthPx / 2;
    const int bx0 = std::max(0, static_cast<int>(std::floor(std::min(x0, x1) - half - 1)));
    const int by0 = std::max(0, static_cast<int>(std::floor(std::min(y0, y1) - half - 1)));
    const int bx1 = std::min(w_ - 1, static_cast<int>(std::ceil(std::max(x0, x1) + half + 1)));
    const int by1 = std::min(h_ - 1, static_cast<int>(std::ceil(std::max(y0, y1) + half + 1)));
    const float dx = x1 - x0, dy = y1 - y0, len2 = dx * dx + dy * dy;
    for (int y = by0; y <= by1; ++y)
        for (int x = bx0; x <= bx1; ++x) {
            // Distance from the pixel's centre to the segment; coverage falls off over one pixel.
            const float px = x + 0.5f - x0, py = y + 0.5f - y0;
            float t = len2 > 0 ? (px * dx + py * dy) / len2 : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            const float ex = px - t * dx, ey = py - t * dy;
            const float cover = half + 0.5f - std::sqrt(ex * ex + ey * ey);
            if (cover <= 0) continue;
            const int a = cover >= 1 ? 255 : static_cast<int>(cover * 255);
            uint8_t* p = px_.data() + (static_cast<size_t>(y) * w_ + x) * 4;
            for (int k = 0; k < 3; ++k) {
                // Keep the darker of what's there and this stroke, so joints don't darken twice.
                const int v = (gray * a + p[k] * (255 - a)) / 255;
                if (v < p[k]) p[k] = static_cast<uint8_t>(v);
            }
        }
}

const SoftCanvas::FontData& SoftCanvas::mainFont(Face f) const {
    if (serif_[f]) return *serif_[f];
    if (f == Italic && serif_[Regular]) return *serif_[Regular];
    return f == Bold ? *fontBold_ : *font_;
}

int SoftCanvas::measureText(std::string_view text, int sizePx, bool bold, bool italic) {
    int w = 0;
    for (size_t i = 0; i < text.size();)
        w += glyph(nextCodepoint(text, i), sizePx, faceOf(bold, italic)).advance;
    return w;
}

void SoftCanvas::drawText(Rect r, std::string_view text, const TextStyle& style,
                          bool colorDisplay) {
    if (!font_ || text.empty()) return;
    uint8_t red, green, blue;
    resolveColor(style.shade, style.accent, colorDisplay, red, green, blue);

    const Face face = faceOf(style.bold, style.italic);
    const FontData& fd = mainFont(face);
    float scale = fd.scale(style.sizePx);
    int textW = measureText(text, style.sizePx, style.bold, style.italic);
    int penX = r.x;
    if (style.align == TextStyle::Align::Center)
        penX = r.x + (r.w - textW) / 2;
    else if (style.align == TextStyle::Align::Right)
        penX = r.x + r.w - textW;
    int fontH = static_cast<int>((fd.ascent - fd.descent) * scale + 0.5f);
    int baselineY = r.y + (r.h - fontH) / 2 + static_cast<int>(fd.ascent * scale + 0.5f);

    for (size_t i = 0; i < text.size();) {
        const Glyph& g = glyph(nextCodepoint(text, i), style.sizePx, face);
        blendGlyph(g, penX, baselineY, r, red, green, blue, style.rotate180);
        penX += g.advance;
    }
}

const SoftCanvas::Glyph& SoftCanvas::glyph(int codepoint, int sizePx, Face face) {
    uint64_t key = (static_cast<uint64_t>(codepoint) << 26) |
                   (static_cast<uint64_t>(sizePx & 0xFFFFFF) << 2) | static_cast<uint64_t>(face);
    auto it = glyphCache_.find(key);
    if (it != glyphCache_.end()) return it->second;

    Glyph g;
    // The main face, or the fallback for characters it lacks (the suit symbols, arrows).
    const FontData* pick = &mainFont(face);
    if (!stbtt_FindGlyphIndex(&pick->info, codepoint)) pick = (face == Bold ? fontBold_ : font_).get();
    FontData& fd = *const_cast<FontData*>(pick);
    float scale = fd.scale(sizePx);
    int adv = 0, lsb = 0;
    stbtt_GetCodepointHMetrics(&fd.info, codepoint, &adv, &lsb);
    g.advance = static_cast<int>(adv * scale + 0.5f);

    int w = 0, h = 0, xoff = 0, yoff = 0;
    unsigned char* bmp =
        stbtt_GetCodepointBitmap(&fd.info, scale, scale, codepoint, &w, &h, &xoff, &yoff);
    if (bmp) {
        g.w = w; g.h = h; g.xoff = xoff; g.yoff = yoff;
        g.alpha.assign(bmp, bmp + static_cast<size_t>(w) * h);
        stbtt_FreeBitmap(bmp, nullptr);
    }
    return glyphCache_.emplace(key, std::move(g)).first->second;
}

void SoftCanvas::blendGlyph(const Glyph& g, int penX, int baselineY, const Rect& clip,
                            uint8_t red, uint8_t green, uint8_t blue, bool rotate180) {
    for (int gy = 0; gy < g.h; ++gy) {
        int y = baselineY + g.yoff + gy;
        if (rotate180) y = clip.y + clip.h - 1 - (y - clip.y);
        if (y < 0 || y >= h_) continue;
        for (int gx = 0; gx < g.w; ++gx) {
            int x = penX + g.xoff + gx;
            if (rotate180) x = clip.x + clip.w - 1 - (x - clip.x);
            if (x < 0 || x >= w_) continue;
            uint8_t a = g.alpha[static_cast<size_t>(gy) * g.w + gx];
            if (!a) continue;
            uint8_t* p = px_.data() + (static_cast<size_t>(y) * w_ + x) * 4;
            p[0] = static_cast<uint8_t>((p[0] * (255 - a) + red * a) / 255);
            p[1] = static_cast<uint8_t>((p[1] * (255 - a) + green * a) / 255);
            p[2] = static_cast<uint8_t>((p[2] * (255 - a) + blue * a) / 255);
        }
    }
    // Glyphs may slightly overhang their layout rect by design; `clip` only anchors the rotation.
}

}  // namespace solitaire
