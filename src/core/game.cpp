#include "core/game.h"

#include <algorithm>
#include <stdexcept>

#include "nlohmann/json.hpp"

namespace solitaire::core {

using nlohmann::json;

// ---------------------------------------------------------------------------------------------
// Deck

namespace {
uint64_t splitmix64(uint64_t& state) {
    uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}
}  // namespace

namespace {
void shuffle(std::vector<Card>& deck, uint32_t seed) {
    uint64_t state = seed;
    for (int i = static_cast<int>(deck.size()) - 1; i > 0; --i) {  // Fisher-Yates
        int j = static_cast<int>(splitmix64(state) % static_cast<uint64_t>(i + 1));
        std::swap(deck[static_cast<size_t>(i)], deck[static_cast<size_t>(j)]);
    }
}
}  // namespace

std::vector<Card> shuffledDeck(uint32_t seed) {
    std::vector<Card> deck;
    deck.reserve(52);
    for (int s = 0; s < 4; ++s)
        for (int r = 1; r <= 13; ++r) deck.push_back({static_cast<uint8_t>(r), static_cast<Suit>(s), false});
    shuffle(deck, seed);
    return deck;
}

std::vector<Card> shuffledSpiderDecks(uint32_t seed, int suits) {
    // 1 suit: eight sets of Spades; 2 suits: four each of Spades and Hearts; 4 suits: two decks.
    static const Suit order[4] = {Suit::Spades, Suit::Hearts, Suit::Diamonds, Suit::Clubs};
    const int n = (suits == 1 || suits == 2) ? suits : 4;
    std::vector<Card> deck;
    deck.reserve(104);
    for (int set = 0; set < 8; ++set)
        for (int r = 1; r <= 13; ++r) deck.push_back({static_cast<uint8_t>(r), order[set % n], false});
    shuffle(deck, seed);
    return deck;
}

std::string rankLabel(int rank) {
    switch (rank) {
        case 1: return "A";
        case 11: return "J";
        case 12: return "Q";
        case 13: return "K";
        default: return std::to_string(rank);
    }
}

std::string describeGame(const Game& g) {
    switch (g.variant()) {
        case Variant::Spiderette: return "Spiderette";
        case Variant::Spider:
            return "Spider, " + std::to_string(g.suits()) + (g.suits() == 1 ? " suit" : " suits");
        case Variant::FreeCell: return g.bakersGame() ? "FreeCell (Baker's Game)" : "FreeCell";
        case Variant::Yukon: return "Yukon";
        case Variant::Scorpion: return g.wasp() ? "Scorpion (Wasp)" : "Scorpion";
        case Variant::FortyThieves: return "Forty Thieves";
        case Variant::Pyramid: return "Pyramid";
        case Variant::TriPeaks: return "TriPeaks";
        case Variant::Golf: return "Golf";
        case Variant::Demon: return g.homeRuleUsed() ? "Demon, Draw 3 then Draw 1"
                                    : g.drawCount() == 3 ? "Demon, Draw 3" : "Demon, Draw 1";
        case Variant::Klondike:
        case Variant::DoubleKlondike: break;
    }
    const std::string name = g.variant() == Variant::DoubleKlondike ? "Double Klondike" : "Klondike";
    if (g.homeRuleUsed()) return name + ", Draw 3 then Draw 1";
    return name + (g.drawCount() == 3 ? ", Draw 3" : ", Draw 1");
}

// ---------------------------------------------------------------------------------------------
// New games

namespace {
// `n` columns of 1..n cards dealt row by row, last card of each column face up; the rest
// becomes the stock (face down, top = back()). Klondike and Spiderette: 7; Double Klondike: 9.
Layout dealColumns(std::vector<Card> deck, int n = 7) {
    Layout l;
    size_t next = 0;
    for (int row = 0; row < n; ++row)
        for (int col = row; col < n; ++col) l.tableau[static_cast<size_t>(col)].push_back(deck[next++]);
    for (int col = 0; col < n; ++col) l.tableau[static_cast<size_t>(col)].back().faceUp = true;
    l.stock.assign(deck.begin() + static_cast<long>(next), deck.end());
    for (auto& c : l.stock) c.faceUp = false;
    return l;
}

// Spider: 54 cards dealt row by row over 10 columns (so the first four get 6, the rest 5), last
// card of each column face up; the other 50 become the stock.
Layout dealSpider(std::vector<Card> deck) {
    Layout l;
    for (size_t i = 0; i < 54; ++i) l.tableau[i % 10].push_back(deck[i]);
    for (int col = 0; col < 10; ++col) l.tableau[static_cast<size_t>(col)].back().faceUp = true;
    l.stock.assign(deck.begin() + 54, deck.end());
    for (auto& c : l.stock) c.faceUp = false;
    return l;
}

// FreeCell: all 52 cards face up, dealt row by row over 8 columns (7 in the first four, 6 after).
Layout dealFreeCell(std::vector<Card> deck) {
    Layout l;
    for (size_t i = 0; i < deck.size(); ++i) {
        deck[i].faceUp = true;
        l.tableau[i % 8].push_back(deck[i]);
    }
    return l;
}
}  // namespace

Game Game::newKlondike(uint32_t seed, int drawCount) {
    Game g;
    g.variant_ = Variant::Klondike;
    g.seed_ = seed;
    g.drawCount_ = drawCount == 1 ? 1 : 3;
    g.startedDrawThree_ = g.drawCount_ == 3;
    g.layout_ = dealColumns(shuffledDeck(seed));
    return g;
}

Game Game::newDoubleKlondike(uint32_t seed, int drawCount) {
    Game g;
    g.variant_ = Variant::DoubleKlondike;
    g.seed_ = seed;
    g.drawCount_ = drawCount == 1 ? 1 : 3;
    g.startedDrawThree_ = g.drawCount_ == 3;
    g.layout_ = dealColumns(shuffledSpiderDecks(seed, 4), 9);
    return g;
}

Game Game::newDemon(uint32_t seed, int drawCount) {
    Game g;
    g.variant_ = Variant::Demon;
    g.seed_ = seed;
    g.drawCount_ = drawCount == 1 ? 1 : 3;
    g.startedDrawThree_ = g.drawCount_ == 3;
    std::vector<Card> deck = shuffledDeck(seed);
    Layout& l = g.layout_;
    size_t next = 0;
    for (int i = 0; i < 13; ++i) l.reserve.push_back(deck[next++]);
    l.reserve.back().faceUp = true;
    l.foundations[0].push_back(deck[next++]);
    l.foundations[0].back().faceUp = true;
    for (int c = 0; c < 4; ++c) {
        l.tableau[static_cast<size_t>(c)].push_back(deck[next++]);
        l.tableau[static_cast<size_t>(c)].back().faceUp = true;
    }
    l.stock.assign(deck.begin() + static_cast<long>(next), deck.end());
    for (auto& c : l.stock) c.faceUp = false;
    return g;
}

Game Game::newPyramid(uint32_t seed) {
    Game g;
    g.variant_ = Variant::Pyramid;
    g.seed_ = seed;
    g.drawCount_ = 1;
    g.startedDrawThree_ = false;
    std::vector<Card> deck = shuffledDeck(seed);
    for (size_t i = 0; i < 28; ++i) {
        deck[i].faceUp = true;
        g.layout_.tableau[i].push_back(deck[i]);
    }
    g.layout_.stock.assign(deck.begin() + 28, deck.end());
    for (auto& c : g.layout_.stock) c.faceUp = false;
    return g;
}

Game Game::newTriPeaks(uint32_t seed) {
    Game g;
    g.variant_ = Variant::TriPeaks;
    g.seed_ = seed;
    g.drawCount_ = 1;
    g.startedDrawThree_ = false;
    std::vector<Card> deck = shuffledDeck(seed);
    for (size_t i = 0; i < 28; ++i) {
        deck[i].faceUp = i >= 18;  // the bottom row of ten
        g.layout_.tableau[i].push_back(deck[i]);
    }
    g.layout_.waste.push_back(deck[28]);
    g.layout_.waste.back().faceUp = true;
    g.layout_.stock.assign(deck.begin() + 29, deck.end());
    for (auto& c : g.layout_.stock) c.faceUp = false;
    return g;
}

Game Game::newYukon(uint32_t seed) {
    // Column c (0..6) gets c face-down cards, then 5 face up (column 0: one card, face up).
    Game g;
    g.variant_ = Variant::Yukon;
    g.seed_ = seed;
    g.drawCount_ = 1;
    g.startedDrawThree_ = false;
    std::vector<Card> deck = shuffledDeck(seed);
    size_t next = 0;
    for (int c = 0; c < 7; ++c) {
        auto& col = g.layout_.tableau[static_cast<size_t>(c)];
        const int down = c, up = c == 0 ? 1 : 5;
        for (int i = 0; i < down + up; ++i) {
            Card card = deck[next++];
            card.faceUp = i >= down;
            col.push_back(card);
        }
    }
    return g;
}

Game Game::newScorpion(uint32_t seed, int downColumns) {
    // 7 columns of 7, row by row; in the first four columns (Scorpion II: three) the top three
    // cards are face down. The last three cards are the stock.
    Game g;
    g.variant_ = Variant::Scorpion;
    g.seed_ = seed;
    g.drawCount_ = 1;
    g.startedDrawThree_ = false;
    const size_t down = downColumns == 3 ? 3 : 4;
    std::vector<Card> deck = shuffledDeck(seed);
    for (size_t i = 0; i < 49; ++i) {
        const size_t row = i / 7, col = i % 7;
        deck[i].faceUp = !(row < 3 && col < down);
        g.layout_.tableau[col].push_back(deck[i]);
    }
    g.layout_.stock.assign(deck.begin() + 49, deck.end());
    for (auto& c : g.layout_.stock) c.faceUp = false;
    return g;
}

Game Game::newFortyThieves(uint32_t seed) {
    // Two decks: 10 columns of 4 cards, all face up; the other 64 cards are the stock.
    Game g;
    g.variant_ = Variant::FortyThieves;
    g.seed_ = seed;
    g.drawCount_ = 1;
    g.startedDrawThree_ = false;
    std::vector<Card> deck = shuffledSpiderDecks(seed, 4);
    for (size_t i = 0; i < 40; ++i) {
        deck[i].faceUp = true;
        g.layout_.tableau[i % 10].push_back(deck[i]);
    }
    g.layout_.stock.assign(deck.begin() + 40, deck.end());
    for (auto& c : g.layout_.stock) c.faceUp = false;
    return g;
}

Game Game::newGolf(uint32_t seed) {
    Game g;
    g.variant_ = Variant::Golf;
    g.seed_ = seed;
    g.drawCount_ = 1;
    g.startedDrawThree_ = false;
    std::vector<Card> deck = shuffledDeck(seed);
    for (size_t i = 0; i < 35; ++i) {  // row by row, so each column gets every seventh card
        deck[i].faceUp = true;
        g.layout_.tableau[i % 7].push_back(deck[i]);
    }
    g.layout_.waste.push_back(deck[35]);
    g.layout_.waste.back().faceUp = true;
    g.layout_.stock.assign(deck.begin() + 36, deck.end());
    for (auto& c : g.layout_.stock) c.faceUp = false;
    return g;
}

void Game::placeSpot(Variant v, int i, int& row, int& x2) {
    if (v == Variant::TriPeaks) {
        // Rows of 3, 6, 9 and 10: the three peak tops, their pairs, then two full rows.
        static const int rowOf[28] = {0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2,
                                      3, 3, 3, 3, 3, 3, 3, 3, 3, 3};
        static const int xOf[28] = {3, 9, 15, 2, 4, 8, 10, 14, 16, 1, 3, 5, 7, 9, 11, 13, 15, 17,
                                    0, 2, 4, 6, 8, 10, 12, 14, 16, 18};
        row = rowOf[i];
        x2 = xOf[i];
        return;
    }
    row = 0;  // Pyramid: row r holds r + 1 places, centred
    while ((row + 1) * (row + 2) / 2 <= i) ++row;
    x2 = (6 - row) + 2 * (i - row * (row + 1) / 2);
}

std::vector<int> Game::cardsOver(int i) const {
    std::vector<int> over;
    if (!usesPlaces(variant_) || i < 0 || i >= 28) return over;
    int row, x2;
    placeSpot(variant_, i, row, x2);
    // Overlapped by the places half a card either side in the row below.
    for (int j = 0; j < 28; ++j) {
        int r2, x;
        placeSpot(variant_, j, r2, x);
        if (r2 == row + 1 && (x == x2 - 1 || x == x2 + 1) && !layout_.tableau[static_cast<size_t>(j)].empty())
            over.push_back(j);
    }
    return over;
}

bool Game::placeFree(int i) const {
    if (!usesPlaces(variant_) || i < 0 || i >= 28) return false;
    if (layout_.tableau[static_cast<size_t>(i)].empty()) return false;
    return cardsOver(i).empty();
}

bool Game::freeOrUnder(int i, PileRef partner) const {
    if (placeFree(i)) return true;
    if (variant_ != Variant::Pyramid || partner.kind != PileKind::Tableau) return false;
    if (layout_.tableau[static_cast<size_t>(i)].empty()) return false;
    const auto over = cardsOver(i);
    return over.size() == 1 && over[0] == partner.index && placeFree(partner.index);
}

int Game::baseRank() const {
    if (variant_ != Variant::Demon) return 1;
    for (int f = 0; f < 4; ++f) {
        const auto& p = layout_.foundations[static_cast<size_t>(f)];
        if (!p.empty()) return p.front().rank;
    }
    return 1;
}

bool Game::follows(int lower, int higher) const {
    return higher == lower + 1 || (variant_ == Variant::Demon && lower == 13 && higher == 1);
}

void Game::fillFromReserve() {
    if (variant_ != Variant::Demon) return;
    for (int c = 0; c < columns() && !layout_.reserve.empty(); ++c) {
        auto& col = layout_.tableau[static_cast<size_t>(c)];
        if (!col.empty()) continue;
        Card top = layout_.reserve.back();
        layout_.reserve.pop_back();
        top.faceUp = true;
        col.push_back(top);
    }
    if (!layout_.reserve.empty()) layout_.reserve.back().faceUp = true;
}

Game Game::newSpiderette(uint32_t seed) {
    Game g;
    g.variant_ = Variant::Spiderette;
    g.seed_ = seed;
    g.drawCount_ = 1;
    g.startedDrawThree_ = false;
    g.layout_ = dealColumns(shuffledDeck(seed));
    return g;
}

Game Game::newSpider(uint32_t seed, int suits) {
    Game g;
    g.variant_ = Variant::Spider;
    g.seed_ = seed;
    g.drawCount_ = 1;
    g.startedDrawThree_ = false;
    g.suits_ = (suits == 1 || suits == 2) ? suits : 4;
    g.layout_ = dealSpider(shuffledSpiderDecks(seed, g.suits_));
    return g;
}

Game Game::newFreeCell(uint32_t seed) {
    Game g;
    g.variant_ = Variant::FreeCell;
    g.seed_ = seed;
    g.drawCount_ = 1;
    g.startedDrawThree_ = false;
    g.layout_ = dealFreeCell(shuffledDeck(seed));
    return g;
}

Game Game::withLayout(Variant v, Layout l, int drawCount) {
    Game g;
    g.variant_ = v;
    g.drawCount_ = (usesWaste(v) && drawCount == 3) ? 3 : 1;
    g.startedDrawThree_ = g.drawCount_ == 3;
    g.layout_ = std::move(l);
    return g;
}

// ---------------------------------------------------------------------------------------------
// Piles

const std::vector<Card>& Game::pile(PileRef p) const {
    switch (p.kind) {
        case PileKind::Stock: return layout_.stock;
        case PileKind::Waste: return layout_.waste;
        case PileKind::Foundation: return layout_.foundations.at(static_cast<size_t>(p.index));
        case PileKind::Tableau: return layout_.tableau.at(static_cast<size_t>(p.index));
        case PileKind::Cell: return layout_.cells.at(static_cast<size_t>(p.index));
        case PileKind::Reserve: return layout_.reserve;
    }
    throw std::logic_error("bad pile");
}

std::vector<Card>& Game::pileMut(PileRef p) {
    return const_cast<std::vector<Card>&>(static_cast<const Game*>(this)->pile(p));
}

void Game::pushHistory() {
    history_.push_back(layout_);
    if (history_.size() > kMaxUndo) history_.erase(history_.begin());
}

void Game::flipExposed() {
    for (auto& col : layout_.tableau)
        if (!col.empty() && !col.back().faceUp) col.back().faceUp = true;
}

void Game::collectCompletedRuns() {
    if (!collectsRuns(variant_)) return;
    for (int c = 0; c < columns(); ++c) {
        auto& col = layout_.tableau[static_cast<size_t>(c)];
        if (col.size() < 13) continue;
        size_t start = col.size() - 13;
        const Card& king = col[start];
        bool complete = king.faceUp && king.rank == 13;
        for (size_t i = start + 1; complete && i < col.size(); ++i)
            complete = col[i].faceUp && col[i].suit == king.suit && col[i].rank + 1 == col[i - 1].rank;
        if (!complete) continue;
        for (int fi = 0; fi < foundationCount(); ++fi) {
            auto& f = layout_.foundations[static_cast<size_t>(fi)];
            if (!f.empty()) continue;
            f.assign(col.begin() + static_cast<long>(start), col.end());
            col.resize(start);
            break;
        }
    }
    flipExposed();
}

namespace {
// The foundation holding `s`, and how high it has been built (0 = not started).
int foundationRank(const Layout& l, int count, Suit s) {
    for (int f = 0; f < count; ++f) {
        const auto& p = l.foundations[static_cast<size_t>(f)];
        if (!p.empty() && p.front().suit == s) return static_cast<int>(p.size());
    }
    return 0;
}
}  // namespace

void Game::autoPlaySafe() {
    if (variant_ != Variant::FreeCell || !autoPlay_) return;
    // A card is safe to send up once nothing still in play could need it as a place to build:
    // Aces and 2s always, otherwise when both opposite-colour cards one rank lower are already
    // up (the usual FreeCell rule).
    auto safe = [&](const Card& c) {
        // Baker's Game: only the card one lower in the same suit could build on it, and that is
        // already up (it had to be, for this one to go up), so every card is safe.
        if (c.rank <= 2 || bakersGame_) return true;
        for (Suit s : {Suit::Spades, Suit::Hearts, Suit::Diamonds, Suit::Clubs})
            if (isRed(s) != isRed(c.suit) && foundationRank(layout_, 4, s) < c.rank - 1) return false;
        return true;
    };
    bool moved = true;
    while (moved) {
        moved = false;
        std::vector<PileRef> sources;
        for (int c = 0; c < columns(); ++c) sources.push_back({PileKind::Tableau, c});
        for (int c = 0; c < kFreeCells; ++c) sources.push_back({PileKind::Cell, c});
        for (PileRef src : sources) {
            auto& from = pileMut(src);
            if (from.empty() || !safe(from.back())) continue;
            for (int f = 0; f < 4; ++f) {
                auto& to = layout_.foundations[static_cast<size_t>(f)];
                const Card& c = from.back();
                bool fits = to.empty() ? c.rank == 1 : (to.back().suit == c.suit && to.back().rank + 1 == c.rank);
                if (!fits) continue;
                to.push_back(c);
                from.pop_back();
                moved = true;
                break;
            }
        }
    }
}

int Game::maxRunLength(PileRef to) const {
    int freeCells = 0, emptyColumns = 0;
    if (variant_ == Variant::FreeCell)
        for (const auto& c : layout_.cells) freeCells += c.empty() ? 1 : 0;
    for (int c = 0; c < columns(); ++c)
        if (layout_.tableau[static_cast<size_t>(c)].empty() && !(to.kind == PileKind::Tableau && to.index == c))
            ++emptyColumns;
    return (freeCells + 1) << emptyColumns;
}

// ---------------------------------------------------------------------------------------------
// Draw mode

bool Game::switchToDrawOne() {
    if (!canSwitchToDrawOne()) return false;
    drawCount_ = 1;
    return true;
}

// ---------------------------------------------------------------------------------------------
// Stock

bool Game::dealBlockedByEmptyColumn() const {
    if (!isSpiderFamily(variant_) || layout_.stock.empty()) return false;
    for (int c = 0; c < columns(); ++c)
        if (layout_.tableau[static_cast<size_t>(c)].empty()) return true;
    return false;
}

bool Game::canDeal() const {
    if (variant_ == Variant::FreeCell) return false;
    if (variant_ == Variant::Pyramid)
        return !layout_.stock.empty() || (!layout_.waste.empty() && layout_.passes < kPyramidPasses);
    if (playsToWaste(variant_) || variant_ == Variant::FortyThieves) return !layout_.stock.empty();
    if (variant_ == Variant::Yukon) return false;
    if (usesWaste(variant_)) return !layout_.stock.empty() || !layout_.waste.empty();
    return !layout_.stock.empty() && !dealBlockedByEmptyColumn();
}

bool Game::deal() {
    if (!canDeal()) return false;
    pushHistory();
    if (playsToWaste(variant_) || variant_ == Variant::FortyThieves) {
        Card c = layout_.stock.back();
        layout_.stock.pop_back();
        c.faceUp = true;
        layout_.waste.push_back(c);
    } else if (variant_ == Variant::Pyramid) {
        if (layout_.stock.empty()) {  // start the next pass
            while (!layout_.waste.empty()) {
                Card c = layout_.waste.back();
                layout_.waste.pop_back();
                c.faceUp = false;
                layout_.stock.push_back(c);
            }
            ++layout_.passes;
        } else {
            Card c = layout_.stock.back();
            layout_.stock.pop_back();
            c.faceUp = true;
            layout_.waste.push_back(c);
        }
    } else if (usesWaste(variant_)) {
        if (layout_.stock.empty()) {  // recycle: unlimited passes
            while (!layout_.waste.empty()) {
                Card c = layout_.waste.back();
                layout_.waste.pop_back();
                c.faceUp = false;
                layout_.stock.push_back(c);
            }
            layout_.wasteFan = 0;
        } else {
            int drawn = 0;
            for (int i = 0; i < drawCount_ && !layout_.stock.empty(); ++i, ++drawn) {
                Card c = layout_.stock.back();
                layout_.stock.pop_back();
                c.faceUp = true;
                layout_.waste.push_back(c);
            }
            layout_.wasteFan = drawn;
        }
    } else {
        for (int ci = 0; ci < columns(); ++ci) {
            auto& col = layout_.tableau[static_cast<size_t>(ci)];
            if (layout_.stock.empty()) break;
            Card c = layout_.stock.back();
            layout_.stock.pop_back();
            c.faceUp = true;
            col.push_back(c);
        }
        collectCompletedRuns();
    }
    ++layout_.moves;
    return true;
}

// ---------------------------------------------------------------------------------------------
// Moves

bool Game::runIsMovable(const std::vector<Card>& cards, int index) const {
    if (index < 0 || index >= static_cast<int>(cards.size())) return false;
    for (size_t i = static_cast<size_t>(index); i < cards.size(); ++i) {
        if (!cards[i].faceUp) return false;
        // Yukon, Scorpion: whatever is on a face-up card goes with it, in order or not.
        if (i == static_cast<size_t>(index) || movesAnyFaceUp(variant_)) continue;
        const Card& above = cards[i - 1];
        const Card& c = cards[i];
        if (!follows(c.rank, above.rank)) return false;
        if (buildsBySuit()) {
            if (c.suit != above.suit) return false;
        } else if (!isSpiderFamily(variant_) && isRed(c.suit) == isRed(above.suit)) {
            return false;
        }
        // Spiderette and Spider: any descending run moves as a unit, whatever the suits; or, with
        // mixed runs off, only a run all in one suit.
        if (isSpiderFamily(variant_) && !mixedRuns_ && c.suit != above.suit) return false;
    }
    return true;
}

bool Game::canPick(PileRef from, int index) const {
    const auto& cards = pile(from);
    if (index < 0 || index >= static_cast<int>(cards.size())) return false;
    switch (from.kind) {
        case PileKind::Stock: return false;
        case PileKind::Waste:  // (TriPeaks, Golf: the waste is where cards go, not where they come from)
            return !playsToWaste(variant_) && index == static_cast<int>(cards.size()) - 1;
        case PileKind::Foundation:  // Klondike and Yukon let the top foundation card come back down
            return (isKlondikeFamily(variant_) || variant_ == Variant::Yukon) &&
                   index == static_cast<int>(cards.size()) - 1;
        case PileKind::Tableau:
            if (variant_ == Variant::Golf) return index == static_cast<int>(cards.size()) - 1;
            if (usesPlaces(variant_)) {
                if (index != 0 || !cards[0].faceUp) return false;
                if (placeFree(from.index)) return true;
                // Pyramid: a card with just one free card on it can go out together with that card.
                const auto over = cardsOver(from.index);
                return variant_ == Variant::Pyramid && over.size() == 1 && placeFree(over[0]);
            }
            if (!runIsMovable(cards, index)) return false;
            // FreeCell, Forty Thieves: no longer than could move onto another (non-empty) column.
            return (variant_ != Variant::FreeCell && variant_ != Variant::FortyThieves) ||
                   static_cast<int>(cards.size()) - index <= maxRunLength({PileKind::Stock, 0});
        case PileKind::Cell: return index == 0;
        case PileKind::Reserve: return index == static_cast<int>(cards.size()) - 1;
    }
    return false;
}

bool Game::fitsOnTableau(const Card& moving, const std::vector<Card>& dest) const {
    if (dest.empty()) return !kingsOnlyOnEmpty() || moving.rank == 13;
    const Card& top = dest.back();
    if (!top.faceUp || !follows(moving.rank, top.rank)) return false;
    if (buildsBySuit()) return top.suit == moving.suit;
    return isSpiderFamily(variant_) || isRed(top.suit) != isRed(moving.suit);
}

bool Game::canMove(PileRef from, int index, PileRef to) const {
    if (from == to || !canPick(from, index)) return false;
    const auto& src = pile(from);
    const Card& moving = src[static_cast<size_t>(index)];
    const int count = static_cast<int>(src.size()) - index;
    if (playsToWaste(variant_)) {  // one rank either side of the waste card
        if (to.kind != PileKind::Waste || layout_.waste.empty()) return false;
        const int a = moving.rank, b = layout_.waste.back().rank;
        if (a == b + 1 || b == a + 1) return true;
        return kingAceWrap_ && ((a == 13 && b == 1) || (a == 1 && b == 13));
    }
    if (variant_ == Variant::Pyramid) {
        // A King goes out alone; anything else pairs with a card adding up to 13. Both must be free,
        // except that one may be covered by the other alone (an Ace lying on a Queen pairs with it).
        const bool fromPlace = from.kind == PileKind::Tableau;
        if (to.kind == PileKind::Foundation)
            return to.index == 0 && moving.rank == 13 && (!fromPlace || placeFree(from.index));
        const auto& other = pile(to);
        if (other.empty() || moving.rank + other.back().rank != 13) return false;
        if (fromPlace && !freeOrUnder(from.index, to)) return false;
        if (to.kind == PileKind::Waste) return true;
        return to.kind == PileKind::Tableau && freeOrUnder(to.index, from);
    }
    switch (to.kind) {
        case PileKind::Stock:
        case PileKind::Waste:
        case PileKind::Reserve: return false;
        case PileKind::Foundation: {
            if (collectsRuns(variant_) || count != 1) return false;
            const auto& f = pile(to);
            if (f.empty()) return moving.rank == baseRank();
            return f.back().suit == moving.suit && follows(f.back().rank, moving.rank);
        }
        case PileKind::Tableau:
            return fitsOnTableau(moving, pile(to)) &&
                   ((variant_ != Variant::FreeCell && variant_ != Variant::FortyThieves) ||
                    count <= maxRunLength(to));
        case PileKind::Cell: return variant_ == Variant::FreeCell && count == 1 && pile(to).empty();
    }
    return false;
}

bool Game::move(PileRef from, int index, PileRef to) {
    if (!canMove(from, index, to)) return false;
    pushHistory();
    if (playsToWaste(variant_)) {
        auto& src = pileMut(from);
        layout_.waste.push_back(src.back());
        src.pop_back();
        if (variant_ == Variant::TriPeaks)
            for (int i = 0; i < 28; ++i)  // turn over what's now uncovered
                if (placeFree(i)) layout_.tableau[static_cast<size_t>(i)].back().faceUp = true;
        ++layout_.moves;
        return true;
    }
    if (variant_ == Variant::Pyramid) {  // the card (and its partner) go out
        auto& out = layout_.foundations[0];
        auto& src = pileMut(from);
        out.push_back(src.back());
        src.pop_back();
        if (to.kind != PileKind::Foundation) {
            auto& other = pileMut(to);
            out.push_back(other.back());
            other.pop_back();
        }
        ++layout_.moves;
        return true;
    }
    auto& src = pileMut(from);
    auto& dst = pileMut(to);
    dst.insert(dst.end(), src.begin() + index, src.end());
    src.resize(static_cast<size_t>(index));
    if (from.kind == PileKind::Waste)  // one fewer from this draw; the previous card shows alone
        layout_.wasteFan = std::max(layout_.waste.empty() ? 0 : 1, layout_.wasteFan - 1);
    flipExposed();
    collectCompletedRuns();
    autoPlaySafe();
    fillFromReserve();
    ++layout_.moves;
    return true;
}

std::optional<PileRef> Game::bestDestination(PileRef from, int index) const {
    if (!canPick(from, index)) return std::nullopt;
    if (playsToWaste(variant_))
        return canMove(from, index, {PileKind::Waste, 0}) ? std::optional<PileRef>(PileRef{PileKind::Waste, 0})
                                                           : std::nullopt;
    if (variant_ == Variant::Pyramid) {
        std::vector<PileRef> targets = {{PileKind::Foundation, 0}};
        for (int i = 27; i >= 0; --i) targets.push_back({PileKind::Tableau, i});
        targets.push_back({PileKind::Waste, 0});
        for (PileRef to : targets)
            if (canMove(from, index, to)) return to;
        return std::nullopt;
    }
    // 1. Foundation (Klondike, single card).
    for (int f = 0; f < foundationCount(); ++f) {
        PileRef to{PileKind::Foundation, f};
        if (canMove(from, index, to)) return to;
    }
    const Card& moving = pile(from)[static_cast<size_t>(index)];
    // Moving a run that is already a whole column onto an empty column achieves nothing.
    const bool wholeColumn = from.kind == PileKind::Tableau && index == 0;
    // 2. A non-empty column; in Spiderette and Spider prefer one where the suit matches.
    std::optional<PileRef> anySuit;
    for (int c = 0; c < columns(); ++c) {
        PileRef to{PileKind::Tableau, c};
        if (pile(to).empty() || !canMove(from, index, to)) continue;
        if (!isSpiderFamily(variant_) || pile(to).back().suit == moving.suit) return to;
        if (!anySuit) anySuit = to;
    }
    if (anySuit) return anySuit;
    // 3. An empty column.
    if (!wholeColumn && from.kind != PileKind::Cell) {
        for (int c = 0; c < columns(); ++c) {
            PileRef to{PileKind::Tableau, c};
            if (pile(to).empty() && canMove(from, index, to)) return to;
        }
    }
    // 4. FreeCell: a free cell, for a single card from a column.
    if (from.kind == PileKind::Tableau) {
        for (int c = 0; c < kFreeCells; ++c) {
            PileRef to{PileKind::Cell, c};
            if (canMove(from, index, to)) return to;
        }
    }
    return std::nullopt;
}

// ---------------------------------------------------------------------------------------------
// End of game

bool Game::isWon() const {
    if (variant_ == Variant::Golf) {
        for (int c = 0; c < 7; ++c)
            if (!layout_.tableau[static_cast<size_t>(c)].empty()) return false;
        return true;
    }
    if (usesPlaces(variant_)) {
        for (int i = 0; i < 28; ++i)
            if (!layout_.tableau[static_cast<size_t>(i)].empty()) return false;
        return true;
    }
    for (int f = 0; f < foundationCount(); ++f)
        if (layout_.foundations[static_cast<size_t>(f)].size() != 13) return false;
    return true;
}

bool Game::canAutoFinish() const {
    if (isWon()) return false;
    if (variant_ == Variant::FreeCell || variant_ == Variant::Yukon || variant_ == Variant::FortyThieves) {
        // Every card face up, no stock or waste left, and every column runs high to low (any
        // suits): cards can go up lowest first.
        if (!layout_.stock.empty() || !layout_.waste.empty()) return false;
        for (const auto& col : layout_.tableau)
            for (const auto& c : col)
                if (!c.faceUp) return false;
        for (int c = 0; c < columns(); ++c) {
            const auto& col = layout_.tableau[static_cast<size_t>(c)];
            for (size_t i = 1; i < col.size(); ++i)
                if (col[i].rank > col[i - 1].rank) return false;
        }
        return true;
    }
    if (variant_ == Variant::Demon)  // columns are always in order, so only the piles matter
        return layout_.stock.empty() && layout_.waste.empty() && layout_.reserve.empty();
    if (!isKlondikeFamily(variant_)) return false;
    if (!layout_.stock.empty() || !layout_.waste.empty()) return false;
    for (const auto& col : layout_.tableau)
        for (const auto& c : col)
            if (!c.faceUp) return false;
    return true;
}

bool Game::autoFinishStep() {
    if (!usesWaste(variant_) && variant_ != Variant::FreeCell && variant_ != Variant::Yukon &&
        variant_ != Variant::FortyThieves)
        return false;
    // Rank above the foundations' base (Demon wraps round), so "lowest" means next needed.
    auto order = [&](int rank) { return (rank - baseRank() + 13) % 13; };
    // Lowest card first, so every move is legal and the foundations fill evenly.
    std::vector<PileRef> sources;
    for (int c = 0; c < columns(); ++c) sources.push_back({PileKind::Tableau, c});
    if (variant_ == Variant::FreeCell)
        for (int c = 0; c < kFreeCells; ++c) sources.push_back({PileKind::Cell, c});
    std::optional<std::pair<PileRef, PileRef>> best;
    int bestRank = 99;
    for (PileRef src : sources) {
        const auto& p = pile(src);
        if (p.empty() || order(p.back().rank) >= bestRank) continue;
        for (int f = 0; f < foundationCount(); ++f) {
            PileRef to{PileKind::Foundation, f};
            if (canMove(src, static_cast<int>(p.size()) - 1, to)) {
                best = std::make_pair(src, to);
                bestRank = order(p.back().rank);
                break;
            }
        }
    }
    if (!best) return false;
    return move(best->first, static_cast<int>(pile(best->first).size()) - 1, best->second);
}

// ---------------------------------------------------------------------------------------------
// Undo

bool Game::undo() {
    if (history_.empty()) return false;
    layout_ = history_.back();
    history_.pop_back();
    return true;
}

// ---------------------------------------------------------------------------------------------
// Persistence

namespace {
int encodeCard(const Card& c) {
    return c.rank | (static_cast<int>(c.suit) << 4) | (c.faceUp ? 64 : 0);
}
Card decodeCard(int v) {
    Card c;
    c.rank = static_cast<uint8_t>(v & 15);
    c.suit = static_cast<Suit>((v >> 4) & 3);
    c.faceUp = (v & 64) != 0;
    if (c.rank < 1 || c.rank > 13) throw std::runtime_error("invalid card");
    return c;
}
std::vector<Card> decodePile(const json& a) {
    std::vector<Card> p;
    for (const auto& v : a) p.push_back(decodeCard(v.get<int>()));
    return p;
}
// Saving writes the JSON text directly: it happens after every move, with up to 200 undo steps,
// and building it through the json library's document tree was most of the time a move took.
// (Loading still uses the library; the format is the same.)
void writePile(std::string& out, const std::vector<Card>& p) {
    out += '[';
    for (size_t i = 0; i < p.size(); ++i) {
        if (i) out += ',';
        out += std::to_string(encodeCard(p[i]));
    }
    out += ']';
}
void writePiles(std::string& out, const std::vector<Card>* piles, int n) {
    out += '[';
    for (int i = 0; i < n; ++i) {
        if (i) out += ',';
        writePile(out, piles[i]);
    }
    out += ']';
}
void writeLayout(std::string& out, const Layout& l, int columns, int foundations) {
    out += "{\"stock\":";
    writePile(out, l.stock);
    out += ",\"waste\":";
    writePile(out, l.waste);
    out += ",\"foundations\":";
    writePiles(out, l.foundations.data(), foundations);
    out += ",\"tableau\":";
    writePiles(out, l.tableau.data(), columns);
    out += ",\"cells\":";
    writePiles(out, l.cells.data(), static_cast<int>(l.cells.size()));
    out += ",\"reserve\":";
    writePile(out, l.reserve);
    out += ",\"passes\":" + std::to_string(l.passes) + ",\"moves\":" + std::to_string(l.moves) +
           ",\"wasteFan\":" + std::to_string(l.wasteFan) + "}";
}
Layout decodeLayout(const json& j, size_t columns, size_t foundations, size_t cards) {
    Layout l;
    l.stock = decodePile(j.at("stock"));
    l.waste = decodePile(j.at("waste"));
    const auto& f = j.at("foundations");
    const auto& t = j.at("tableau");
    if (f.size() != foundations || t.size() != columns) throw std::runtime_error("invalid layout");
    for (size_t i = 0; i < foundations; ++i) l.foundations[i] = decodePile(f[i]);
    for (size_t i = 0; i < columns; ++i) l.tableau[i] = decodePile(t[i]);
    if (j.contains("cells")) {  // saves from before FreeCell have none
        const auto& c = j.at("cells");
        if (c.size() != kFreeCells) throw std::runtime_error("invalid layout: cells");
        for (size_t i = 0; i < kFreeCells; ++i) {
            l.cells[i] = decodePile(c[i]);
            if (l.cells[i].size() > 1) throw std::runtime_error("invalid layout: cells");
        }
    }
    if (j.contains("reserve")) l.reserve = decodePile(j.at("reserve"));
    l.passes = j.value("passes", 1);
    l.moves = j.at("moves").get<int>();
    l.wasteFan = j.value("wasteFan", static_cast<int>(std::min<size_t>(3, l.waste.size())));
    size_t total = l.stock.size() + l.waste.size();
    for (const auto& p : l.foundations) total += p.size();
    for (const auto& p : l.tableau) total += p.size();
    for (const auto& p : l.cells) total += p.size();
    total += l.reserve.size();
    if (total != cards) throw std::runtime_error("invalid layout: card count");
    return l;
}
}  // namespace

std::string Game::toJson() const {
    const char* name = variant_ == Variant::Klondike     ? "Klondike"
                       : variant_ == Variant::Spiderette ? "Spiderette"
                       : variant_ == Variant::Spider     ? "Spider"
                       : variant_ == Variant::FreeCell   ? "FreeCell"
                       : variant_ == Variant::Demon      ? "Demon"
                       : variant_ == Variant::Pyramid    ? "Pyramid"
                       : variant_ == Variant::TriPeaks   ? "TriPeaks"
                       : variant_ == Variant::Golf       ? "Golf"
                       : variant_ == Variant::Yukon      ? "Yukon"
                       : variant_ == Variant::Scorpion   ? "Scorpion"
                       : variant_ == Variant::FortyThieves ? "FortyThieves"
                                                         : "DoubleKlondike";
    std::string out;
    out.reserve(4096 + std::min<size_t>(history_.size(), 200) * 512);
    out += "{\"schemaVersion\":1,\"variant\":\"";
    out += name;
    out += "\",\"seed\":" + std::to_string(seed_) + ",\"suits\":" + std::to_string(suits_) +
           ",\"drawCount\":" + std::to_string(drawCount_) +
           ",\"startedDrawThree\":" + (startedDrawThree_ ? "true" : "false") + ",\"layout\":";
    writeLayout(out, layout_, columns(), foundationCount());
    // Keep the save small: only the most recent part of the undo history is stored.
    out += ",\"history\":[";
    const size_t from = history_.size() > 200 ? history_.size() - 200 : 0;
    for (size_t i = from; i < history_.size(); ++i) {
        if (i > from) out += ',';
        writeLayout(out, history_[i], columns(), foundationCount());
    }
    out += "]}";
    return out;
}

Game Game::fromJson(const std::string& text) {
    json j = json::parse(text);
    if (!j.is_object() || j.value("schemaVersion", 0) != 1) throw std::runtime_error("invalid save");
    Game g;
    std::string v = j.at("variant").get<std::string>();
    if (v == "Klondike") g.variant_ = Variant::Klondike;
    else if (v == "Spiderette") g.variant_ = Variant::Spiderette;
    else if (v == "Spider") g.variant_ = Variant::Spider;
    else if (v == "FreeCell") g.variant_ = Variant::FreeCell;
    else if (v == "DoubleKlondike") g.variant_ = Variant::DoubleKlondike;
    else if (v == "Demon") g.variant_ = Variant::Demon;
    else if (v == "Pyramid") g.variant_ = Variant::Pyramid;
    else if (v == "TriPeaks") g.variant_ = Variant::TriPeaks;
    else if (v == "Golf") g.variant_ = Variant::Golf;
    else if (v == "Yukon") g.variant_ = Variant::Yukon;
    else if (v == "Scorpion") g.variant_ = Variant::Scorpion;
    else if (v == "FortyThieves") g.variant_ = Variant::FortyThieves;
    else throw std::runtime_error("invalid save: variant");
    g.seed_ = j.at("seed").get<uint32_t>();
    g.drawCount_ = j.at("drawCount").get<int>() == 1 ? 1 : 3;
    g.startedDrawThree_ = j.value("startedDrawThree", g.drawCount_ == 3);
    const int suits = j.value("suits", 4);
    g.suits_ = (g.variant_ == Variant::Spider && (suits == 1 || suits == 2)) ? suits : 4;
    const auto cols = static_cast<size_t>(g.columns()), founds = static_cast<size_t>(g.foundationCount());
    const auto cards = static_cast<size_t>(g.cardCount());
    g.layout_ = decodeLayout(j.at("layout"), cols, founds, cards);
    for (const auto& h : j.value("history", json::array()))
        g.history_.push_back(decodeLayout(h, cols, founds, cards));
    return g;
}

}  // namespace solitaire::core
