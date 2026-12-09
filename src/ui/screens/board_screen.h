#pragma once
#include <optional>
#include <string>
#include <vector>

#include "ui/board_view.h"
#include "ui/icons.h"
#include "ui/screens/screen.h"
#include "ui/widgets.h"

namespace solitaire::ui {

// The game. Tapping a card selects it (and everything on top of it); tapping a pile then moves
// it there. Tapping the selected card again moves it up to a foundation if it can go there, and
// otherwise does nothing. With the "Move straight away" setting, the first tap moves a card to its
// best place. Tapping the stock deals. The bar: Exit (the game is always saved), New (pick a
// game), Undo, Settings (for the game being played), and Draw 1 / Finish when they apply.
class BoardScreen : public Screen {
public:
    explicit BoardScreen(App& app);
    void draw() override;
    void onTap(Tap tap) override;
    // Called when the app is idle: updates the clock and battery line when they change.
    void onTick(uint32_t activeSeconds) override;

private:
    enum class Ask { None, PickGame, DrawOne, Won, CantDeal };

    void layoutBar();
    void drawBar(Renderer& r, const Theme& t);
    void refresh(Rect dirty);          // redraw everything, refresh only `dirty` on screen
    bool doMove(core::PileRef from, int index, core::PileRef to);
    void afterChange(Rect dirty);      // save, check for a win, refresh
    void select(std::optional<BoardHit> hit);
    void openDialog(Ask kind);
    void autoFinish();
    Rect barArea() const;
    Rect statusArea() const;
    std::string statusText();  // what the status line shows now (clock|game|battery)
    std::vector<std::string> gameTexts() const;  // the game's part of it, longest first
    void drawStatus(Renderer& r, const Theme& t);

    BoardView view_;
    std::optional<BoardHit> selection_;
    Ask ask_ = Ask::None;
    std::optional<Dialog> dialog_;

    Button exit_{}, new_{}, undo_{}, settings_{}, extra_{};  // extra: "Draw 1" (Klondike Draw 3) or "Finish"
    Icon extraIcon_ = Icon::Finish;
    std::string shownStatus_;  // clock/battery as last drawn
};

}  // namespace solitaire::ui
