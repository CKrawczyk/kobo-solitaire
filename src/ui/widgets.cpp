#include <algorithm>
#include "ui/widgets.h"

#include <cstdio>

namespace solitaire::ui {

namespace {
void drawFrame(Renderer& r, Rect box, int thickness, Gray shade) {
    r.fillRect({box.x, box.y, box.w, thickness}, shade);
    r.fillRect({box.x, box.y + box.h - thickness, box.w, thickness}, shade);
    r.fillRect({box.x, box.y, thickness, box.h}, shade);
    r.fillRect({box.x + box.w - thickness, box.y, thickness, box.h}, shade);
}

std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> out;
    size_t start = 0;
    while (true) {
        size_t nl = s.find('\n', start);
        if (nl == std::string::npos) {
            out.push_back(s.substr(start));
            return out;
        }
        out.push_back(s.substr(start, nl - start));
        start = nl + 1;
    }
}
}  // namespace

void Button::draw(Renderer& r, const Theme& t) const {
    Gray bg = toggled ? Gray::Light : Gray::White;
    r.fillRect(rect, bg);
    drawFrame(r, rect, toggled ? t.mm(0.8) : t.mm(0.35), enabled ? Gray::Black : Gray::Mid);
    TextStyle st;
    st.sizePx = textPx > 0 ? textPx : t.textPx;
    st.shade = enabled ? Gray::Black : Gray::Mid;
    st.bold = toggled;
    r.drawText(rect, label, st);
}

void Label::draw(Renderer& r, const Theme& t) const {
    TextStyle st;
    st.sizePx = sizePx > 0 ? sizePx : t.textPx;
    st.bold = bold;
    st.align = align;
    r.drawText(rect, text, st);
}

Dialog Dialog::info(std::string title, std::string message, std::string okLabel) {
    Dialog d;
    d.title_ = std::move(title);
    d.message_ = std::move(message);
    d.buttons_.push_back({{}, std::move(okLabel)});
    return d;
}

Dialog Dialog::confirm(std::string title, std::string message, std::string cancelLabel,
                       std::string confirmLabel) {
    Dialog d;
    d.title_ = std::move(title);
    d.message_ = std::move(message);
    d.buttons_.push_back({{}, std::move(cancelLabel)});
    d.buttons_.push_back({{}, std::move(confirmLabel)});
    return d;
}

Dialog Dialog::choice(std::string title, std::string message, std::vector<std::string> options) {
    Dialog d;
    d.title_ = std::move(title);
    d.message_ = std::move(message);
    d.stacked_ = true;
    for (auto& o : options) d.buttons_.push_back({{}, std::move(o)});
    return d;
}

void Dialog::layout(const Theme& t, const DisplayInfo& d) {
    // A plain panel: the title and message, then the buttons along the bottom edge to edge,
    // divided by rules (stacked lists: one row each).
    const int lines = message_.empty() ? 0 : static_cast<int>(splitLines(message_).size());
    const int lineH = t.textPx * 3 / 2;
    int w = std::min(d.width - 2 * t.touchTargetPx, t.mm(95.0));
    const int n = static_cast<int>(buttons_.size());
    const int rowH = t.touchTargetPx;
    int cols = 1, rows = n;
    const int textH = t.mm(4) + t.titlePx * 8 / 10 * 14 / 10 + lines * lineH + t.mm(4);
    auto heightFor = [&](int r) { return textH + (stacked_ ? r * rowH : rowH); };
    if (stacked_ && heightFor(n) > d.height - 2 * t.pad) {  // a long list sideways: two columns
        cols = 2;
        rows = (n + 1) / 2;
        w = std::min(d.width - 2 * t.touchTargetPx, 2 * t.mm(95.0));
    }
    const int h = heightFor(rows);
    box_ = {(d.width - w) / 2, (d.height - h) / 2, w, h};
    const int by = box_.y + textH;
    if (stacked_) {
        for (int i = 0; i < n; ++i)
            buttons_[i].rect = {box_.x + (i / rows) * (w / cols), by + (i % rows) * rowH, w / cols, rowH};
        return;
    }
    for (int i = 0; i < n; ++i)
        buttons_[i].rect = {box_.x + w * i / n, by, w * (i + 1) / n - w * i / n, rowH};
}

void Dialog::draw(Renderer& r, const Theme& t) const {
    r.fillRect(box_, Gray::White);
    drawFrame(r, box_, t.mm(0.5), Gray::Black);

    TextStyle st;
    st.sizePx = t.titlePx * 8 / 10;
    st.bold = true;
    const int titleH = st.sizePx * 14 / 10;
    int y = box_.y + t.mm(4);
    r.drawText({box_.x + t.pad, y, box_.w - 2 * t.pad, titleH}, title_, st);
    y += titleH;
    const int lineH = t.textPx * 3 / 2;
    st.bold = false;
    st.sizePx = t.textPx;
    for (const std::string& line : splitLines(message_)) {
        r.drawText({box_.x + t.pad, y, box_.w - 2 * t.pad, lineH}, line, st);
        y += lineH;
    }
    // Buttons: a rule over each, a rule between neighbours.
    const int line = std::max(2, t.thinLine);
    for (size_t i = 0; i < buttons_.size(); ++i) {
        const Button& b = buttons_[i];
        r.fillRect({b.rect.x, b.rect.y, b.rect.w, line}, Gray::Black);
        if (b.rect.x > box_.x) r.fillRect({b.rect.x, b.rect.y, line, b.rect.h}, Gray::Black);
        TextStyle bs;
        bs.sizePx = t.textPx;
        bs.shade = b.enabled ? Gray::Black : Gray::Mid;
        r.drawText(b.rect, b.label, bs);
    }
}

int Dialog::hitButton(Tap tap) const {
    for (size_t i = 0; i < buttons_.size(); ++i)
        if (buttons_[i].hit(tap)) return static_cast<int>(i);
    return -1;
}

std::string formatTime(uint32_t seconds) {
    char buf[16];
    uint32_t h = seconds / 3600, m = (seconds / 60) % 60, s = seconds % 60;
    if (h > 0)
        std::snprintf(buf, sizeof buf, "%u:%02u:%02u", h, m, s);
    else
        std::snprintf(buf, sizeof buf, "%u:%02u", m, s);
    return buf;
}

}  // namespace solitaire::ui
