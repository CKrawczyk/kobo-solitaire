#include "ui/page.h"

#include <algorithm>
#include <cmath>
#include <ctime>

#include "ui/app.h"
#include "ui/icons.h"

namespace solitaire::ui {

std::string clockText() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    char buf[16];
    std::strftime(buf, sizeof buf, "%I:%M %p", &local);
    std::string s = buf;
    if (!s.empty() && s[0] == '0') s.erase(0, 1);
    return s;
}

namespace {
std::string batteryText(BatteryStatus b) {
    if (b.percent < 0) return "";
    return (b.charging ? "Charging  " : "") + std::to_string(b.percent) + "%";
}
}  // namespace

std::string statusKey(BatteryStatus battery, const std::vector<std::string>& centre) {
    return clockText() + "|" + (centre.empty() ? "" : centre.front()) + "|" + batteryText(battery);
}

Rect turnButtonRect(const Theme& t, int width) {
    const int w = t.mm(11);
    return {width - w, 0, w, t.statusH};
}

bool showTurnButton(App& app) { return app.settings().turnScreen == core::Settings::TurnScreen::Button; }

void drawStatusLine(Renderer& r, const Theme& t, int width, BatteryStatus b,
                    const std::vector<std::string>& centre, bool turnButton) {
    const Rect line{0, 0, width, t.statusH};
    r.fillRect({0, 0, width, statusLineHeight(t)}, Gray::White);
    TextStyle st;
    st.sizePx = t.smallPx;
    st.shade = Gray::Black;
    st.align = TextStyle::Align::Left;
    const std::string clock = clockText();
    r.drawText({t.pad, line.y, width / 2, line.h}, clock, st);
    const int clockW = r.textWidth(clock, st);
    // A rule under the line, as in Kobo's books.
    r.fillRect({0, t.statusH, width, t.thinLine}, Gray::Black);

    int right = width - t.pad;  // right edge of the battery
    if (turnButton) {
        // A half-turn arrow at the end of the line; the battery moves along to make room.
        const Rect b2 = turnButtonRect(t, width);
        const int size = line.h * 70 / 100;
        drawIcon(r, Icon::Turn, {b2.x + (b2.w - size) / 2 + t.pad / 4, line.y + (line.h - size) / 2, size, size},
                 static_cast<float>(t.mm(0.35)), Gray::Black);
        right = b2.x;
    }
    int batteryX = right;  // left edge of the battery and its percentage
    const std::string battery = batteryText(b);
    if (!battery.empty()) {
        // A small battery: outline, tip, and a fill for the level; the percentage to its left.
        const int ih = line.h * 45 / 100, iw = ih * 2, tip = std::max(2, ih / 5);
        const int ix = right - iw - tip, iy = line.y + (line.h - ih) / 2;
        const int stroke = std::max(2, t.thinLine);
        r.fillRect({ix, iy, iw, ih}, Gray::Black);
        r.fillRect({ix + stroke, iy + stroke, iw - 2 * stroke, ih - 2 * stroke}, Gray::White);
        r.fillRect({ix + iw, iy + ih / 4, tip, ih / 2}, Gray::Black);
        const int inner = iw - 4 * stroke;
        r.fillRect({ix + 2 * stroke, iy + 2 * stroke, inner * std::max(0, b.percent) / 100, ih - 4 * stroke}, Gray::Black);
        st.align = TextStyle::Align::Right;
        r.drawText({width / 2, line.y, ix - t.gap - width / 2, line.h}, battery, st);
        batteryX = ix - t.gap - r.textWidth(battery, st);
    }

    // The middle, kept clear of the clock and the battery on either side.
    st.italic = true;
    st.align = TextStyle::Align::Center;
    const int room = std::min(width / 2 - t.pad - clockW, batteryX - width / 2) * 2 - 2 * t.gap;
    for (const std::string& text : centre)
        if (r.textWidth(text, st) <= room) {
            r.drawText(line, text, st);
            break;
        }
}

void TextButton::draw(Renderer& r, const Theme& t) const {
    TextStyle st;
    st.sizePx = t.textPx;
    r.drawText(rect, label, st);
    const int w = r.textWidth(label, st);
    const int y = rect.y + rect.h / 2 + t.textPx * 62 / 100;
    r.fillRect({rect.x + (rect.w - w) / 2, y, w, std::max(2, t.thinLine)}, Gray::Black);
}

void ListRow::draw(Renderer& r, const Theme& t) const {
    r.fillRect(rect, Gray::White);
    const int markW = rect.w < t.mm(70) ? t.mm(6) : t.mm(9);  // narrower in a two-column list
    TextStyle st;
    st.sizePx = t.textPx * 13 / 10;
    st.accent = (redMark && t.color) ? Color::Red : Color::None;
    if (!mark.empty()) r.drawText({rect.x, rect.y, markW, rect.h}, mark, st);

    const int chevron = t.mm(5);
    const int x = rect.x + (mark.empty() ? 0 : markW + t.gap);
    const int w = rect.x + rect.w - chevron - t.gap - x;
    const int titlePx = t.textPx * 115 / 100;
    // The detail wraps onto a second line if it must (narrow columns), a little smaller if even
    // two lines wouldn't hold it.
    TextStyle ds;
    ds.align = TextStyle::Align::Left;
    ds.shade = Gray::Dark;
    // Keep a separating dot with the word before it, so a line never starts with one.
    std::string text = detail;
    for (size_t at; (at = text.find(" \u00B7 ")) != std::string::npos;)
        text.replace(at, 1, "\u00A0");
    std::vector<std::string> lines;
    auto wrap = [&](int size) {
        ds.sizePx = size;
        lines.clear();
        std::string line, word;
        for (size_t i = 0; i <= text.size(); ++i) {
            if (i < text.size() && text[i] != ' ') {
                word += text[i];
                continue;
            }
            const std::string trial = line.empty() ? word : line + " " + word;
            if (!line.empty() && r.textWidth(trial, ds) > w) {
                lines.push_back(line);
                line = word;
            } else {
                line = trial;
            }
            word.clear();
        }
        if (!line.empty()) lines.push_back(line);
        for (const auto& l : lines)
            if (r.textWidth(l, ds) > w) return false;
        return lines.size() <= 2;
    };
    int detailPx = t.smallPx;
    if (!text.empty())
        while (!wrap(detailPx) && detailPx > t.smallPx * 7 / 10) detailPx -= std::max(1, t.smallPx / 20);
    if (lines.size() > 2) lines.resize(2);
    const int lineH = detailPx * 13 / 10;
    const int block = titlePx * 12 / 10 + static_cast<int>(lines.size()) * lineH;
    const int top = rect.y + (rect.h - block) / 2;
    st = {};
    st.align = TextStyle::Align::Left;
    st.sizePx = titlePx;
    st.bold = true;
    while (st.sizePx > titlePx * 8 / 10 && r.textWidth(title, st) > w) --st.sizePx;  // a long name
    r.drawText({x, top, w, titlePx * 12 / 10}, title, st);
    for (size_t i = 0; i < lines.size(); ++i)
        r.drawText({x, top + titlePx * 12 / 10 + static_cast<int>(i) * lineH, w, lineH}, lines[i], ds);
    // An arrow pointing on, and the rule.
    const float cx = static_cast<float>(rect.x + rect.w - chevron / 2), cy = rect.y + rect.h / 2.0f;
    const float a = chevron * 0.22f;
    const float pts[] = {cx - a / 2, cy - a, cx + a / 2, cy, cx - a / 2, cy + a};
    r.strokePolyline(pts, 3, static_cast<float>(t.mm(0.4)), Gray::Black);
    r.fillRect({rect.x, rect.y + rect.h - t.thinLine, rect.w, t.thinLine}, Gray::Black);
}

void Choice::draw(Renderer& r, const Theme& t) const {
    const int radius = t.mm(2.0);
    const float cx = static_cast<float>(rect.x + radius + t.mm(0.5)), cy = rect.y + rect.h / 2.0f;
    std::vector<float> ring;
    for (int i = 0; i <= 48; ++i) {
        const float a = i * 6.2831853f / 48;
        ring.push_back(cx + radius * std::cos(a));
        ring.push_back(cy + radius * std::sin(a));
    }
    r.strokePolyline(ring.data(), 49, static_cast<float>(t.mm(0.35)), Gray::Black);
    if (chosen) {
        const float dot[] = {cx, cy};
        r.strokePolyline(dot, 1, radius * 1.1f, Gray::Black);
    }
    TextStyle st;
    st.sizePx = t.textPx;
    st.bold = chosen;
    st.align = TextStyle::Align::Left;
    const int x = static_cast<int>(cx) + radius + t.mm(2);
    const int room = rect.x + rect.w - x - t.mm(1);
    while (st.sizePx > t.textPx * 3 / 4 && r.textWidth(label, st) > room) --st.sizePx;  // a long label
    r.drawText({x, rect.y, rect.x + rect.w - x, rect.h}, label, st);
}

int Page::margin() const { return app_.theme().mm(4.5); }

int Page::headerHeight(bool subtitle) const {
    const Theme& t = app_.theme();
    return statusLineHeight(t) + t.mm(4) + t.titlePx * 12 / 10 + (subtitle ? t.textPx * 3 / 2 : 0) + t.mm(3);
}

int Page::drawHeader(const std::string& title, const std::string& subtitle) {
    Renderer& r = app_.renderer();
    const Theme& t = app_.theme();
    const DisplayInfo d = r.info();
    r.fillRect({0, 0, d.width, d.height}, Gray::White);
    drawStatusLine(r, t, d.width, app_.battery(), {}, showTurnButton(app_));
    shownStatus_ = statusKey(app_.battery(), {});

    int y = statusLineHeight(t) + t.mm(4);
    TextStyle st;
    st.align = TextStyle::Align::Left;
    st.bold = true;
    st.sizePx = t.titlePx;
    r.drawText({margin(), y, d.width - 2 * margin(), t.titlePx * 12 / 10}, title, st);
    y += t.titlePx * 12 / 10;
    if (!subtitle.empty()) {
        st.bold = false;
        st.italic = true;
        st.sizePx = t.textPx;
        r.drawText({margin(), y, d.width - 2 * margin(), t.textPx * 3 / 2}, subtitle, st);
        y += t.textPx * 3 / 2;
    }
    return y + t.mm(3);
}

void Page::onTick(uint32_t) {
    if (statusKey(app_.battery(), {}) == shownStatus_) return;
    draw();
    app_.renderer().flushStatus({0, 0, app_.renderer().info().width, statusLineHeight(app_.theme())});
}

}  // namespace solitaire::ui
