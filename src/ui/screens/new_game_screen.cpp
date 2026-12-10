#include "ui/screens/new_game_screen.h"

#include <algorithm>
#include <string>

#include "ui/app.h"
#include "ui/screens/rules_screen.h"

namespace solitaire::ui {

using core::Variant;

const std::vector<Variant>& NewGameScreen::games() {
    // Families together: Klondike's, FreeCell's, Spider's, then the ones played onto a pile.
    static const std::vector<Variant> list = {
        Variant::Klondike,   Variant::DoubleKlondike, Variant::Yukon,    Variant::Demon,
        Variant::FreeCell,   Variant::FortyThieves,   Variant::Spiderette, Variant::Spider,
        Variant::Scorpion,   Variant::Pyramid,        Variant::TriPeaks, Variant::Golf};
    return list;
}

NewGameScreen::NewGameScreen(App& app) : Page(app) {
    const core::Game& g = app_.game();
    inProgress_ = app_.hasGame() && g.moves() > 0;
}

void NewGameScreen::layout() {
    const Theme& t = app_.theme();
    const DisplayInfo d = app_.renderer().info();
    const core::Settings& s = app_.settings();
    const std::string draw = s.klondikeDraw == 1 ? "Draw 1" : "Draw 3";
    const std::string dot = " · ";
    struct Line { const char* mark; bool red; std::string detail; };
    const std::string suits = std::to_string(s.spiderSuits) + (s.spiderSuits == 1 ? " suit" : " suits");
    const Line lines[] = {
        {"\u2660", false, draw + dot + "build down in alternating colours"},
        {"\u2665", true, draw + dot + "two decks, nine columns"},
        {"\u2663", false, "No stock" + dot + "any face-up card moves"},
        {"\u2666", true, draw + dot + "a 13-card reserve"},
        {"\u2660", false, (s.bakersGame ? "By suit" : "Alternating colours") + dot + "four free cells"},
        {"\u2665", true, "Two decks" + dot + "by suit, one card at a time"},
        {"\u2663", false, "One deck" + dot + "build runs from King to Ace"},
        {"\u2666", true, suits + dot + "two decks, ten columns"},
        {"\u2660", false, "By suit" + dot + "any face-up card moves"},
        {"\u2665", true, "Remove pairs that add up to 13"},
        {"\u2663", false, "One higher or lower" + dot + "played sideways"},
        {"\u2666", true, "One higher or lower" + dot + "seven columns of five"},
    };
    const int n = static_cast<int>(games().size());
    rows_.assign(n, ListRow{});

    const int footerH = t.touchTargetPx + t.mm(3);
    cancel_.rect = {0, d.height - footerH, d.width, t.touchTargetPx};
    cancel_.label = "Cancel";

    // Rows fill the space between the title and Cancel: one column, or two when the screen is
    // sideways and they'd be too thin.
    const int top = headerHeight(true);
    const int avail = cancel_.rect.y - t.mm(2) - top;
    // One column if each row gets room for a name and a line about it; otherwise two or three
    // (sideways), with room for the line about it to wrap.
    int cols = 1;
    if (avail / n < t.mm(11))
        while (cols < 3 && avail / ((n + cols - 1) / cols) < t.mm(14.5)) ++cols;
    const int perCol = (n + cols - 1) / cols;
    const int rowH = std::min(avail / perCol, t.mm(15));
    const int m = margin(), colGap = t.mm(6);
    const int colW = (d.width - 2 * m - (cols - 1) * colGap) / cols;
    for (int i = 0; i < n; ++i) {
        ListRow& row = rows_[i];
        row.rect = {m + (i / perCol) * (colW + colGap), top + (i % perCol) * rowH, colW, rowH};
        row.mark = lines[i].mark;
        row.redMark = lines[i].red;
        row.title = RulesScreen::title(games()[i]);
        row.detail = lines[i].detail;
    }
}

void NewGameScreen::draw() {
    layout();
    Renderer& r = app_.renderer();
    const Theme& t = app_.theme();
    const int top = drawHeader("New game", inProgress_ ? "The game you're playing will be lost."
                                                        : "Pick a game to play.");
    (void)top;
    // A rule over the first row of each column (each row draws the one under it).
    for (const ListRow& row : rows_)
        if (row.rect.y == rows_.front().rect.y)
            r.fillRect({row.rect.x, row.rect.y - t.thinLine, row.rect.w, t.thinLine}, Gray::Black);
    for (const ListRow& row : rows_) row.draw(r, t);
    cancel_.draw(r, t);
}

void NewGameScreen::onTap(Tap tap) {
    for (size_t i = 0; i < rows_.size(); ++i)
        if (rows_[i].hit(tap)) {
            app_.startNewGame(games()[i]);
            app_.showBoard();  // replaces this screen; nothing below may touch members
            return;
        }
    if (cancel_.hit(tap)) app_.pop();
}

}  // namespace solitaire::ui
