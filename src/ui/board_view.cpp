#include "ui/board_view.h"

#include <algorithm>
#include <string>
#include <vector>

namespace solitaire::ui {

using core::Card;
using core::Game;
using core::PileKind;
using core::PileRef;

namespace {
const char* suitGlyph(core::Suit s, bool outlined) {
    switch (s) {
        case core::Suit::Spades: return "♠";
        case core::Suit::Hearts: return outlined ? "♡" : "♥";
        case core::Suit::Diamonds: return outlined ? "♢" : "♦";
        case core::Suit::Clubs: return "♣";
    }
    return "?";
}

void frame(Renderer& r, Rect b, int t, Gray shade) {
    r.fillRect({b.x, b.y, b.w, t}, shade);
    r.fillRect({b.x, b.y + b.h - t, b.w, t}, shade);
    r.fillRect({b.x, b.y, t, b.h}, shade);
    r.fillRect({b.x + b.w - t, b.y, t, b.h}, shade);
}
}  // namespace

BoardGeometry computeGeometry(const DisplayInfo& d, const Theme& t, int columns) {
    BoardGeometry g;
    g.width = d.width;
    g.height = d.height;
    g.margin = t.pad;
    g.gap = t.mm(1.0);
    g.columns = columns;
    g.cardW = (d.width - 2 * g.margin - (columns - 1) * g.gap) / columns;
    g.cardH = g.cardW * 3 / 2;  // a little taller than a real card: room for a big index
    g.radius = std::max(4, g.cardW / 12);
    g.border = std::max(2, t.mm(0.25));
    g.statusY = 0;
    g.statusH = t.statusH;
    g.barH = t.mm(11.5);
    g.barY = d.height - g.barH;
    g.topY = g.statusY + g.statusH + t.mm(2.5);
    g.tableauY = g.topY + g.cardH + t.mm(3.0);
    g.bottom = g.barY - t.pad;
    g.bottomRowY = g.bottom - g.cardH;
    g.fanDx = g.cardW * 40 / 100;  // wide enough to read "10" on the cards underneath
    g.downDy = g.cardH * 11 / 100;
    g.upDy = g.cardH * 30 / 100;  // shows the whole corner index (rank and suit)
    g.minUpDy = g.cardH * 22 / 100;
    return g;
}

Rect BoardView::stockRect(const Game& game) const {
    if (game.variant() == core::Variant::Pyramid) return {g_.colX(0), g_.bottomRowY, g_.cardW, g_.cardH};
    if (game.variant() == core::Variant::TriPeaks) return {g_.colX(3), trackY(game), g_.cardW, g_.cardH};
    if (game.variant() == core::Variant::Golf) return {g_.colX(2), trackY(game), g_.cardW, g_.cardH};
    if (core::collectsRuns(game.variant()))
        return {g_.colX(game.columns() - 1), g_.bottomRowY, g_.cardW, g_.cardH};
    return {g_.colX(0), g_.topY, g_.cardW, g_.cardH};
}

bool BoardView::foundationsAtBottom(const Game& game) const {
    return core::collectsRuns(game.variant()) || game.variant() == core::Variant::DoubleKlondike;
}

int BoardView::wasteY(const Game& game) const {
    return core::usesPlaces(game.variant()) || game.variant() == core::Variant::Golf ? trackY(game) : g_.topY;
}

int BoardView::placeStep(const Game& game) const {
    // How far each row of places sits below the one above: enough to show the index of the cards
    // underneath (TriPeaks has only four rows, so its cards can show a little more).
    return g_.cardH * (game.variant() == core::Variant::TriPeaks ? 55 : 48) / 100;
}

int BoardView::trackY(const Game& game) const {
    // TriPeaks: stock and waste just under the peaks. Pyramid, Golf: along the bottom of the screen.
    if (game.variant() == core::Variant::TriPeaks)
        return g_.topY + 3 * placeStep(game) + g_.cardH + g_.cardH / 3;
    return g_.bottomRowY;
}

Rect BoardView::placeRect(const Game& game, int i) const {
    int row, x2;
    Game::placeSpot(game.variant(), i, row, x2);
    const int step = g_.cardW + g_.gap;
    return {g_.colX(0) + x2 * step / 2, g_.topY + row * placeStep(game), g_.cardW, g_.cardH};
}

int BoardView::wasteX(const Game& game) const {
    if (game.variant() == core::Variant::Golf) return g_.colX(4);
    return game.variant() == core::Variant::TriPeaks ? g_.colX(5) : g_.colX(1);
}

int BoardView::firstFoundationCol(const Game& game) const {
    // The top row: free cells then foundations (FreeCell); stock, waste and 8 foundations (Forty
    // Thieves); otherwise stock, waste, a gap, and 4 foundations.
    if (game.variant() == core::Variant::FreeCell) return core::kFreeCells;
    if (game.variant() == core::Variant::FortyThieves) return 2;
    return 3;
}

Rect BoardView::foundationRect(const Game& game, int f) const {
    if (game.variant() == core::Variant::Pyramid) return {g_.colX(6), g_.bottomRowY, g_.cardW, g_.cardH};
    if (foundationsAtBottom(game)) return {g_.colX(f), g_.bottomRowY, g_.cardW, g_.cardH};
    return {g_.colX(firstFoundationCol(game) + f), g_.topY, g_.cardW, g_.cardH};
}

int BoardView::tableauTop(const Game& game) const {
    return core::collectsRuns(game.variant()) || game.variant() == core::Variant::Golf ? g_.topY : g_.tableauY;
}

int BoardView::tableauBottom(const Game& game) const {
    const bool bottomRow = foundationsAtBottom(game) || game.variant() == core::Variant::Golf;
    return bottomRow ? g_.bottomRowY - (g_.tableauY - g_.topY - g_.cardH) : g_.bottom;
}

int BoardView::tableauY(const Game& game, int col, int index) const {
    const auto& cards = game.pile({PileKind::Tableau, col});
    const int n = static_cast<int>(cards.size());
    const int top = tableauTop(game);
    if (n == 0 || index <= 0) return top;
    // Natural spacing, squeezed if the column would run off the screen.
    int naturalDown = 0, naturalUp = 0;
    for (int i = 0; i < n - 1; ++i) (cards[static_cast<size_t>(i)].faceUp ? naturalUp : naturalDown)++;
    const int available = tableauBottom(game) - top - g_.cardH;
    int downDy = g_.downDy, upDy = g_.upDy;
    if (naturalDown * downDy + naturalUp * upDy > available && naturalUp > 0) {
        upDy = std::max(g_.minUpDy, (available - naturalDown * downDy) / naturalUp);
    }
    // Still too long: scale everything to fit (rare, extreme columns).
    long total = static_cast<long>(naturalDown) * downDy + static_cast<long>(naturalUp) * upDy;
    double scale = (total > available && total > 0) ? static_cast<double>(available) / total : 1.0;
    double y = top;
    for (int i = 0; i < index && i < n; ++i)
        y += (cards[static_cast<size_t>(i)].faceUp ? upDy : downDy) * scale;
    return static_cast<int>(y);
}

int BoardView::gridColumns(const Game& game) {
    const auto v = game.variant();
    if (v == core::Variant::TriPeaks) return 10;
    return (v == core::Variant::Demon || v == core::Variant::Pyramid) ? 7 : game.columns();
}

int BoardView::tableauX(const Game& game, int col) const {
    return g_.colX(col + (game.variant() == core::Variant::Demon ? 3 : 0));
}

Rect BoardView::reserveRect(const Game& game, int index) const {
    // Demon: fanned down under the waste, face-down cards close together, top card in full.
    const int n = static_cast<int>(game.layout().reserve.size());
    if (index < 0 || index >= n) return {};
    return {g_.colX(1), g_.tableauY + index * g_.downDy, g_.cardW, g_.cardH};
}

Rect BoardView::cardRect(const Game& game, PileRef pile, int index) const {
    const auto& cards = game.pile(pile);
    const int n = static_cast<int>(cards.size());
    if (index < 0 || index >= n) return {};
    switch (pile.kind) {
        case PileKind::Stock: return stockRect(game);
        case PileKind::Waste: {
            // Draw 3: only the cards left from the latest draw are fanned (at least the top card).
            const int shown = game.drawCount() == 3
                                  ? std::clamp(game.layout().wasteFan, 1, std::min(3, n))
                                  : 1;
            const int first = n - shown;
            if (index < first) return {};
            return {wasteX(game) + (index - first) * g_.fanDx, wasteY(game), g_.cardW, g_.cardH};
        }
        case PileKind::Foundation: return foundationRect(game, pile.index);
        case PileKind::Tableau:
            if (core::usesPlaces(game.variant())) return placeRect(game, pile.index);
            return {tableauX(game, pile.index), tableauY(game, pile.index, index), g_.cardW, g_.cardH};
        case PileKind::Cell: return cellRect(pile.index);
        case PileKind::Reserve: return reserveRect(game, index);
    }
    return {};
}

Rect BoardView::pileArea(const Game& game, PileRef pile) const {
    switch (pile.kind) {
        case PileKind::Stock: return stockRect(game);
        case PileKind::Waste: return {wasteX(game), wasteY(game), g_.cardW + 2 * g_.fanDx, g_.cardH};
        case PileKind::Foundation: return foundationRect(game, pile.index);
        case PileKind::Cell: return cellRect(pile.index);
        case PileKind::Reserve: return {g_.colX(1), g_.tableauY, g_.cardW, 12 * g_.downDy + g_.cardH};
        case PileKind::Tableau: {
            if (core::usesPlaces(game.variant())) return placeRect(game, pile.index);
            const int top = tableauTop(game);
            return {tableauX(game, pile.index), top, g_.cardW, tableauBottom(game) - top};
        }
    }
    return {};
}

std::optional<BoardHit> BoardView::hit(const Game& game, Point p) const {
    if (p.y < g_.topY - g_.gap || p.y > g_.bottom) return std::nullopt;
    // Nearest column, so taps in the narrow gaps still count.
    int col = (p.x - g_.margin + g_.gap / 2) / (g_.cardW + g_.gap);
    col = std::clamp(col, 0, gridColumns(game) - 1);
    auto topIndex = [&](PileRef r) {
        int n = static_cast<int>(game.pile(r).size());
        return n > 0 ? n - 1 : -1;
    };

    const int rowGap = g_.tableauY - g_.topY - g_.cardH;
    if (game.variant() == core::Variant::Golf && p.y >= trackY(game) - rowGap / 2) {  // stock, waste
        if (stockRect(game).contains(p)) return BoardHit{{PileKind::Stock, 0}, topIndex({PileKind::Stock, 0})};
        Rect waste = pileArea(game, {PileKind::Waste, 0});
        waste.w = g_.cardW;
        if (waste.contains(p)) return BoardHit{{PileKind::Waste, 0}, topIndex({PileKind::Waste, 0})};
        return std::nullopt;
    }
    if (core::usesPlaces(game.variant())) {
        if (p.y >= trackY(game) - rowGap / 2) {  // stock, waste, (Pyramid) cards out
            const bool pyr = game.variant() == core::Variant::Pyramid;
            Rect waste = pileArea(game, {PileKind::Waste, 0});
            waste.w = g_.cardW;
            if (stockRect(game).contains(p)) return BoardHit{{PileKind::Stock, 0}, topIndex({PileKind::Stock, 0})};
            if (waste.contains(p)) return BoardHit{{PileKind::Waste, 0}, topIndex({PileKind::Waste, 0})};
            if (pyr && foundationRect(game, 0).contains(p))
                return BoardHit{{PileKind::Foundation, 0}, topIndex({PileKind::Foundation, 0})};
            return std::nullopt;
        }
        for (int i = 27; i >= 0; --i) {  // front rows first
            PileRef r{PileKind::Tableau, i};
            if (!game.pile(r).empty() && placeRect(game, i).contains(p)) return BoardHit{r, 0};
        }
        return std::nullopt;
    }
    if (game.variant() == core::Variant::FreeCell) {
        if (p.y < g_.topY + g_.cardH + rowGap / 2) {  // top row: free cells, then foundations
            PileRef r = col < core::kFreeCells ? PileRef{PileKind::Cell, col}
                                               : PileRef{PileKind::Foundation, col - core::kFreeCells};
            return BoardHit{r, topIndex(r)};
        }
    } else if (core::dealsToWaste(game.variant()) || game.variant() == core::Variant::Yukon) {
        if (p.y < g_.topY + g_.cardH + rowGap / 2) {  // top row: stock, waste, foundations
            const bool hasStock = game.variant() != core::Variant::Yukon;
            if (hasStock && col == 0) return BoardHit{{PileKind::Stock, 0}, topIndex({PileKind::Stock, 0})};
            Rect waste = pileArea(game, {PileKind::Waste, 0});
            if (game.drawCount() == 1) waste.w = g_.cardW;  // no fan: the next column is a foundation
            if (hasStock && p.x >= waste.x && p.x < waste.x + waste.w)
                return BoardHit{{PileKind::Waste, 0}, topIndex({PileKind::Waste, 0})};
            const int first = firstFoundationCol(game);
            if (col >= first && col - first < game.foundationCount() && !foundationsAtBottom(game)) {
                PileRef f{PileKind::Foundation, col - first};
                return BoardHit{f, topIndex(f)};
            }
            return std::nullopt;
        }
    }
    if (foundationsAtBottom(game) && p.y >= g_.bottomRowY - rowGap / 2) {  // bottom row
        if (core::collectsRuns(game.variant()) && col == game.columns() - 1)
            return BoardHit{{PileKind::Stock, 0}, topIndex({PileKind::Stock, 0})};
        if (col < game.foundationCount()) {
            PileRef f{PileKind::Foundation, col};
            return BoardHit{f, topIndex(f)};
        }
        return std::nullopt;
    }

    if (game.variant() == core::Variant::Demon) {  // the demon pile left, the columns right
        if (col < 3) {
            PileRef r{PileKind::Reserve, 0};
            return BoardHit{r, topIndex(r)};
        }
        col -= 3;
    }
    PileRef t{PileKind::Tableau, col};
    const int n = static_cast<int>(game.pile(t).size());
    for (int i = n - 1; i >= 0; --i) {
        Rect r = cardRect(game, t, i);
        int bottomY = (i == n - 1) ? r.y + r.h : cardRect(game, t, i + 1).y;
        if (p.y >= r.y && p.y < bottomY) return BoardHit{t, i};
    }
    return BoardHit{t, -1};  // empty space in the column: still a destination
}

// ---------------------------------------------------------------------------------------------
// Drawing

namespace {
// Traditional pip layouts for 2-10, as (column, row) on a 3 x 7 grid: column 0/1/2 = left, centre,
// right; row 0 = top ... 6 = bottom (half rows for the 7, 8 and 10). Pips below the middle row are
// drawn upside down, as on real cards.
struct Pip { int col; float row; };
const std::vector<Pip>& pipLayout(int rank) {
    static const std::vector<Pip> layouts[11] = {
        {}, {},
        {{1, 0}, {1, 6}},                                                         // 2
        {{1, 0}, {1, 3}, {1, 6}},                                                 // 3
        {{0, 0}, {2, 0}, {0, 6}, {2, 6}},                                         // 4
        {{0, 0}, {2, 0}, {1, 3}, {0, 6}, {2, 6}},                                 // 5
        {{0, 0}, {2, 0}, {0, 3}, {2, 3}, {0, 6}, {2, 6}},                         // 6
        {{0, 0}, {2, 0}, {1, 1.5f}, {0, 3}, {2, 3}, {0, 6}, {2, 6}},              // 7
        {{0, 0}, {2, 0}, {1, 1.5f}, {0, 3}, {2, 3}, {1, 4.5f}, {0, 6}, {2, 6}},   // 8
        {{0, 0}, {2, 0}, {0, 2}, {2, 2}, {1, 3}, {0, 4}, {2, 4}, {0, 6}, {2, 6}}, // 9
        {{0, 0}, {2, 0}, {1, 1}, {0, 2}, {2, 2}, {0, 4}, {2, 4}, {1, 5}, {0, 6}, {2, 6}}, // 10
    };
    return layouts[rank >= 2 && rank <= 10 ? rank : 0];
}
}  // namespace

void BoardView::drawCard(Renderer& r, const Theme& t, Rect b, const Card& c) const {
    r.fillRoundRect(b, g_.radius, Gray::Black);
    r.fillRoundRect({b.x + g_.border, b.y + g_.border, b.w - 2 * g_.border, b.h - 2 * g_.border},
                    std::max(1, g_.radius - g_.border), Gray::White);

    const bool red = core::isRed(c.suit);
    const bool outlined = red && !t.color;  // black-and-white: red suits drawn as outlines
    const char* suit = suitGlyph(c.suit, outlined);
    TextStyle st;
    st.shade = Gray::Black;
    st.accent = (red && t.color) ? Color::Red : Color::None;

    // Corner index, laid out like Kobo's cards: a narrow column at the very edge, rank with the
    // suit under it. Covered cards in a column show exactly this on their visible strip.
    const int edge = std::max(2, b.w * 2 / 100);
    const int rankPx = b.w * 23 / 100;
    const int smallPx = b.w * 17 / 100;
    const int indexW = b.w * 17 / 100;  // just the width of a digit: the pips start right after
    const int top = b.y + b.h * 2 / 100;
    const Rect rankBox{b.x + edge, top, indexW, rankPx};
    const Rect suitBox{b.x + edge, top + rankPx, indexW, smallPx};
    // "10" is two digits: set them tight (each against the middle of the index column) and a
    // little smaller; its pips are drawn smaller and further in to leave it room.
    auto drawRank = [&](Rect box, bool rotated) {
        st.bold = true;
        st.rotate180 = rotated;
        if (c.rank != 10) {
            st.sizePx = rankPx;
            st.align = TextStyle::Align::Center;
            r.drawText(box, core::rankLabel(c.rank), st);
            return;
        }
        st.sizePx = rankPx * 88 / 100;
        // Wider than the one-digit column (anchored at the card's edge, either way up).
        const int w10 = b.w * 22 / 100;
        const Rect tb{rotated ? box.x + box.w - w10 : box.x, box.y, w10, box.h};
        // Literata's serifed 1 needs a hair of space before the 0 (no pulling together).
        const int half = tb.w / 2, tuck = -std::max(1, b.w / 100);
        const Rect left{tb.x, tb.y, half + tuck, tb.h};
        const Rect right{tb.x + half - tuck, tb.y, tb.w - half + tuck, tb.h};
        // Alignment applies before the 180-degree turn, which mirrors it.
        st.align = rotated ? TextStyle::Align::Left : TextStyle::Align::Right;
        r.drawText(left, rotated ? "0" : "1", st);
        st.align = rotated ? TextStyle::Align::Right : TextStyle::Align::Left;
        r.drawText(right, rotated ? "1" : "0", st);
    };
    auto flip = [&](Rect box) { return Rect{b.x + b.w - (box.x - b.x) - box.w, b.y + b.h - (box.y - b.y) - box.h, box.w, box.h}; };
    drawRank(rankBox, false);
    st.bold = false;
    st.rotate180 = false;
    st.align = TextStyle::Align::Center;
    st.sizePx = smallPx;
    r.drawText(suitBox, suit, st);

    // The same index upside down in the bottom-right corner.
    drawRank(flip(rankBox), true);
    st.bold = false;
    st.rotate180 = true;
    st.align = TextStyle::Align::Center;
    st.sizePx = smallPx;
    r.drawText(flip(suitBox), suit, st);
    st.rotate180 = false;

    // Face of the card.
    const auto& pips = pipLayout(c.rank);
    if (pips.empty()) {
        // Ace, Jack, Queen, King: one large suit symbol (as on Kobo's cards).
        st.sizePx = b.w * (c.rank == 1 ? 72 : 64) / 100;
        r.drawText({b.x, b.y + b.h * 20 / 100, b.w, b.h * 60 / 100}, suit, st);
        return;
    }
    // Large pips on a grid filling the card between the two narrow index columns (as Kobo's).
    // The columns overlap horizontally: centre-column pips always sit between side-column rows.
    // Sized like Kobo's own cards: each pip's ink is about a quarter of the card's width, and the
    // side columns start right where the corner index ends. The 10's wider index ("10") needs
    // its pips a touch smaller and further in.
    const bool ten = c.rank == 10;
    const int pipPx = b.w * (ten ? 32 : 37) / 100;
    const int side = b.w * (ten ? 15 : 18) / 100;  // side-column offset from the centre
    const int colX[3] = {b.w / 2 - side, b.w / 2, b.w / 2 + side};
    const float rowTop = b.h * 0.13f, rowBottom = b.h * 0.87f;
    st.sizePx = pipPx;
    for (const Pip& p : pips) {
        const int cx = b.x + colX[p.col];
        const int cy = b.y + static_cast<int>(rowTop + (rowBottom - rowTop) * p.row / 6.0f);
        st.rotate180 = p.row > 3.0f;
        r.drawText({cx - pipPx, cy - pipPx / 2, pipPx * 2, pipPx}, suit, st);
    }
}

void BoardView::drawBack(Renderer& r, const Theme& t, Rect b) const {
    r.fillRoundRect(b, g_.radius, Gray::Black);
    const int ring = g_.border * 3;
    r.fillRoundRect({b.x + g_.border, b.y + g_.border, b.w - 2 * g_.border, b.h - 2 * g_.border},
                    std::max(1, g_.radius - g_.border), Gray::White);
    // Plain fill: fine hatching would itself cause rainbows on a colour e-ink screen.
    r.fillRoundRect({b.x + ring, b.y + ring, b.w - 2 * ring, b.h - 2 * ring},
                    std::max(1, g_.radius - ring), t.color ? Gray::Dark : Gray::Mid,
                    t.color ? Color::Navy : Color::None);
}

void BoardView::drawSlot(Renderer& r, const Theme& t, Rect b, const char* hint) const {
    (void)t;
    r.fillRoundRect(b, g_.radius, Gray::Mid);
    const int th = std::max(2, g_.border);
    r.fillRoundRect({b.x + th, b.y + th, b.w - 2 * th, b.h - 2 * th}, std::max(1, g_.radius - th),
                    Gray::White);
    if (hint && *hint) {
        TextStyle st;
        st.sizePx = b.w * 40 / 100;
        st.shade = Gray::Mid;
        r.drawText(b, hint, st);
    }
}

void BoardView::drawSelection(Renderer& r, const Theme& t, Rect b) const {
    const int th = t.mm(0.9);
    frame(r, {b.x - th / 2, b.y - th / 2, b.w + th, b.h + th}, th, Gray::Black);
}

void BoardView::draw(Renderer& r, const Theme& t, const Game& game,
                     std::optional<BoardHit> selection) const {
    const bool pyramid = game.variant() == core::Variant::Pyramid;
    const bool places = core::usesPlaces(game.variant());
    const bool waste = core::dealsToWaste(game.variant()) || places || core::playsToWaste(game.variant());

    // Stock (none in FreeCell or Yukon).
    if (game.variant() != core::Variant::FreeCell && game.variant() != core::Variant::Yukon) {
        PileRef s{PileKind::Stock, 0};
        Rect b = stockRect(game);
        const auto& stock = game.pile(s);
        if (!stock.empty()) {
            drawBack(r, t, b);
            // Spiderette, Spider, Scorpion: deals left; TriPeaks, Golf, Forty Thieves: cards left.
            const bool tri = core::playsToWaste(game.variant()) || game.variant() == core::Variant::FortyThieves;
            if (!waste || tri) {
                TextStyle st;
                st.bold = true;
                st.sizePx = b.w * 34 / 100;
                st.shade = Gray::White;
                const auto cols = static_cast<size_t>(game.columns());
                int deals = tri ? static_cast<int>(stock.size()) : static_cast<int>((stock.size() + cols - 1) / cols);
                const int bw = deals >= 10 ? b.w * 2 / 3 : b.w / 2;  // room for two digits
                r.fillRoundRect({b.x + (b.w - bw) / 2, b.y + b.h / 2 - st.sizePx * 6 / 10, bw, st.sizePx * 12 / 10},
                                g_.radius, Gray::Black);
                r.drawText({b.x, b.y + b.h / 2 - st.sizePx * 6 / 10, b.w, st.sizePx * 12 / 10},
                           std::to_string(deals), st);
            }
        } else {
            drawSlot(r, t, b, (waste && game.canDeal()) ? "↻" : "");
        }
    }

    // Waste (Klondike, Double Klondike, Demon).
    if (waste) {
        PileRef w{PileKind::Waste, 0};
        const auto& waste = game.pile(w);
        if (waste.empty()) {
            drawSlot(r, t, {wasteX(game), wasteY(game), g_.cardW, g_.cardH}, "");
        } else {
            for (int i = 0; i < static_cast<int>(waste.size()); ++i) {
                Rect b = cardRect(game, w, i);
                if (b.w > 0) drawCard(r, t, b, waste[static_cast<size_t>(i)]);
            }
        }
    }

    // Demon pile.
    if (game.variant() == core::Variant::Demon) {
        const auto& reserve = game.layout().reserve;
        if (reserve.empty()) drawSlot(r, t, {g_.colX(1), g_.tableauY, g_.cardW, g_.cardH}, "");
        for (int i = 0; i < static_cast<int>(reserve.size()); ++i) {
            Rect b = reserveRect(game, i);
            if (reserve[static_cast<size_t>(i)].faceUp) drawCard(r, t, b, reserve[static_cast<size_t>(i)]);
            else drawBack(r, t, b);
        }
    }

    // Free cells (FreeCell).
    if (game.variant() == core::Variant::FreeCell) {
        for (int c = 0; c < core::kFreeCells; ++c) {
            const auto& cards = game.pile({PileKind::Cell, c});
            if (cards.empty()) drawSlot(r, t, cellRect(c), "");
            else drawCard(r, t, cellRect(c), cards.back());
        }
    }

    // Foundations.
    for (int f = 0; f < game.foundationCount(); ++f) {
        PileRef p{PileKind::Foundation, f};
        const auto& cards = game.pile(p);
        Rect b = pileArea(game, p);
        const bool spider = core::collectsRuns(game.variant());
        const std::string base = pyramid ? "" : spider ? "K" : core::rankLabel(game.baseRank());
        if (cards.empty()) drawSlot(r, t, b, base.c_str());
        else drawCard(r, t, b, spider ? cards.front() : cards.back());  // Spiderette / Spider: show the King
    }

    // Pyramid, TriPeaks: top row first, so each row overlaps the one above.
    if (places) {
        for (int i = 0; i < 28; ++i) {
            const auto& cards = game.pile({PileKind::Tableau, i});
            if (cards.empty()) continue;
            if (cards.back().faceUp) drawCard(r, t, placeRect(game, i), cards.back());
            else drawBack(r, t, placeRect(game, i));
        }
    }

    // Tableau.
    for (int c = 0; c < game.columns() && !places; ++c) {
        PileRef p{PileKind::Tableau, c};
        const auto& cards = game.pile(p);
        if (cards.empty()) {
            // "K" where only a King may go (Klondike, Double Klondike, Yukon, Scorpion).
            drawSlot(r, t, {tableauX(game, c), tableauTop(game), g_.cardW, g_.cardH},
                     core::kingsOnEmpty(game.variant()) ? "K" : "");
            continue;
        }
        for (int i = 0; i < static_cast<int>(cards.size()); ++i) {
            Rect b = cardRect(game, p, i);
            if (cards[static_cast<size_t>(i)].faceUp) drawCard(r, t, b, cards[static_cast<size_t>(i)]);
            else drawBack(r, t, b);
        }
    }

    // Selection outline around the picked-up card and everything on top of it.
    if (selection && selection->index >= 0) {
        const auto& cards = game.pile(selection->pile);
        Rect first = cardRect(game, selection->pile, selection->index);
        Rect last = cardRect(game, selection->pile, static_cast<int>(cards.size()) - 1);
        if (first.w > 0 && last.w > 0) drawSelection(r, t, first.unite(last));
    }
}

}  // namespace solitaire::ui
