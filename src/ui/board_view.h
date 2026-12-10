#pragma once
// Board geometry, hit testing and card drawing. Renderer-agnostic; no game logic.
#include <optional>

#include "core/game.h"
#include "platform/renderer.h"
#include "ui/theme.h"

namespace solitaire::ui {

struct BoardGeometry {
    int width = 0, height = 0;
    int columns = 7;
    int margin = 0, gap = 0;
    int cardW = 0, cardH = 0, radius = 0, border = 0;
    int statusY = 0, statusH = 0;  // clock, game and battery line along the top (a rule under it)
    int barY = 0, barH = 0;   // button bar along the bottom (a rule above it)
    int topY = 0;             // stock / waste / foundations row
    int tableauY = 0;         // first tableau card
    int bottom = 0;           // lowest usable y
    int bottomRowY = 0;       // Spiderette / Spider: foundations (left) and stock (right) along the bottom
    int fanDx = 0;            // Draw 3 waste fan
    int downDy = 0, upDy = 0; // tableau overlap for face-down / face-up cards (before squeezing)
    int minUpDy = 0;          // squeezing never goes below this (rank and suit must stay readable)

    int colX(int col) const { return margin + col * (cardW + gap); }
    // Button `i` of `count` in the bar, all the same width, edge to edge.
    Rect barSlot(int i, int count) const {
        return {width * i / count, barY, width * (i + 1) / count - width * i / count, barH};
    }
};

// `columns`: 7 (Klondike, Spiderette) or 10 (Spider); cards are sized to fit them across.
BoardGeometry computeGeometry(const DisplayInfo& d, const Theme& t, int columns);

// A tap on the board: a pile and the card index in it, or index -1 for the pile's empty base.
struct BoardHit {
    core::PileRef pile;
    int index = -1;
};

class BoardView {
public:
    explicit BoardView(BoardGeometry g) : g_(g) {}
    const BoardGeometry& geometry() const { return g_; }

    // Pile positions. Klondike (like Kobo's): stock, waste and foundations along the top. Spiderette
    // and Spider (like Kobo's): columns start at the top, foundations bottom-left, stock bottom-right, so the
    // two games are easy to tell apart at a glance.
    Rect stockRect(const core::Game& game) const;
    Rect foundationRect(const core::Game& game, int f) const;
    int firstFoundationCol(const core::Game& game) const;  // top-row column of foundation 0
    // Demon (like Kobo's): stock and waste top left, foundations top right, the four columns under
    // the foundations and the demon pile fanned down under the waste. Laid out on a 7-column grid.
    static int gridColumns(const core::Game& game);  // card widths: the grid's column count
    int tableauX(const core::Game& game, int col) const;
    Rect reserveRect(const core::Game& game, int index) const;
    // Pyramid / TriPeaks: the 28 places from the top of the screen. Pyramid's stock, waste and
    // cards out go along the bottom; TriPeaks' stock and waste just under the peaks.
    Rect placeRect(const core::Game& game, int i) const;
    int placeStep(const core::Game& game) const;
    int trackY(const core::Game& game) const;
    int wasteX(const core::Game& game) const;
    int wasteY(const core::Game& game) const;
    // Spiderette, Spider and Double Klondike (8 foundations, too many for the top row).
    bool foundationsAtBottom(const core::Game& game) const;
    // FreeCell (like Kobo's): free cells top-left, foundations top-right, 8 columns below.
    Rect cellRect(int c) const { return {g_.colX(c), g_.topY, g_.cardW, g_.cardH}; }
    int tableauTop(const core::Game& game) const;
    int tableauBottom(const core::Game& game) const;  // lowest y a column may reach

    // Where card `index` of a pile is drawn (empty Rect if not drawn).
    Rect cardRect(const core::Game& game, core::PileRef pile, int index) const;
    // The whole screen area a pile can occupy (for hit testing and partial refreshes).
    Rect pileArea(const core::Game& game, core::PileRef pile) const;
    std::optional<BoardHit> hit(const core::Game& game, Point p) const;

    // Draws the stock, waste, foundations and tableau (not the button bar). `selection`
    // highlights the picked-up card and everything on top of it.
    void draw(Renderer& r, const Theme& t, const core::Game& game,
              std::optional<BoardHit> selection) const;

private:
    int tableauY(const core::Game& game, int col, int index) const;
    void drawCard(Renderer& r, const Theme& t, Rect box, const core::Card& c) const;
    void drawBack(Renderer& r, const Theme& t, Rect box) const;
    void drawSlot(Renderer& r, const Theme& t, Rect box, const char* hint) const;
    void drawSelection(Renderer& r, const Theme& t, Rect box) const;

    BoardGeometry g_;
};

}  // namespace solitaire::ui
