#pragma once
// The look shared by the game and its full-screen pages (New game, Settings, Rules): a status line
// along the top (clock, what's going on, battery) with a rule under it, a serif title, rows divided
// by thin rules, and plain underlined text for the way back.
#include <string>
#include <vector>

#include "platform/battery.h"
#include "platform/input.h"
#include "platform/renderer.h"
#include "ui/screens/screen.h"
#include "ui/theme.h"

namespace solitaire::ui { class App; }

namespace solitaire::ui {

// "7:34 AM", as Kobo's own status bar shows it.
std::string clockText();

// The status line across the top of the screen: clock left, battery right and, in the middle, the
// first of `centre` that fits between them (longest first; may be empty).
void drawStatusLine(Renderer& r, const Theme& t, int width, BatteryStatus battery,
                    const std::vector<std::string>& centre, bool turnButton = false);
// The turn-the-screen button at the right-hand end of the status line (when shown): tapping it
// turns the picture half a turn. The whole height of the line, so it's easy to hit.
Rect turnButtonRect(const Theme& t, int width);
// Whether the settings ask for that button.
bool showTurnButton(App& app);
// Height of the status line and its rule (what to refresh when it changes).
inline int statusLineHeight(const Theme& t) { return t.statusH + t.thinLine; }
// What the status line shows now, as one string (redraw when it changes).
std::string statusKey(BatteryStatus battery, const std::vector<std::string>& centre);

// A line of text that acts as a button, underlined (Cancel, Back).
struct TextButton {
    Rect rect;
    std::string label;
    void draw(Renderer& r, const Theme& t) const;
    bool hit(Tap tap) const { return rect.contains({tap.x, tap.y}); }
};

// A row in a list: a mark (a suit symbol), a name over a line of description, and an arrow on the
// right; a rule along its bottom. The whole row is the button.
struct ListRow {
    Rect rect;
    std::string mark;
    bool redMark = false;
    std::string title, detail;
    void draw(Renderer& r, const Theme& t) const;
    bool hit(Tap tap) const { return rect.contains({tap.x, tap.y}); }
};

// A choice in a setting: a round button and its label; filled in when chosen.
struct Choice {
    Rect rect;
    std::string label;
    bool chosen = false;
    void draw(Renderer& r, const Theme& t) const;
    bool hit(Tap tap) const { return rect.contains({tap.x, tap.y}); }
};

// A full-screen page with the status line, a title and an optional line under it in italics.
class Page : public Screen {
public:
    using Screen::Screen;
    void onTick(uint32_t) override;

protected:
    int margin() const;  // left and right
    int headerHeight(bool subtitle) const;  // what drawHeader takes
    // Clears the screen and draws the status line and the title; returns the y below them.
    int drawHeader(const std::string& title, const std::string& subtitle);

private:
    std::string shownStatus_;
};

}  // namespace solitaire::ui
