#include "doctest/doctest.h"

#include <random>
#include <set>

#include "core/game.h"
#include "core/settings.h"

using namespace solitaire::core;

namespace {
Card up(int rank, Suit s) { return {static_cast<uint8_t>(rank), s, true}; }
Card down(int rank, Suit s) { return {static_cast<uint8_t>(rank), s, false}; }
const PileRef kStock{PileKind::Stock, 0};
const PileRef kWaste{PileKind::Waste, 0};
const PileRef kReserve{PileKind::Reserve, 0};
PileRef col(int i) { return {PileKind::Tableau, i}; }
PileRef fnd(int i) { return {PileKind::Foundation, i}; }
PileRef cell(int i) { return {PileKind::Cell, i}; }

size_t totalCards(const Game& g) {
    const Layout& l = g.layout();
    size_t n = l.stock.size() + l.waste.size();
    for (const auto& p : l.foundations) n += p.size();
    for (const auto& p : l.tableau) n += p.size();
    for (const auto& p : l.cells) n += p.size();
    n += l.reserve.size();
    return n;
}

// Every card of the starting deck(s) is still somewhere, exactly once (Spider has two of each).
std::multiset<int> cardIds(const Game& g) {
    std::multiset<int> ids;
    auto add = [&](const std::vector<Card>& p) {
        for (const auto& c : p) ids.insert(c.rank * 4 + static_cast<int>(c.suit));
    };
    const Layout& l = g.layout();
    add(l.stock); add(l.waste);
    for (const auto& p : l.foundations) add(p);
    for (const auto& p : l.tableau) add(p);
    for (const auto& p : l.cells) add(p);
    add(l.reserve);
    return ids;
}

bool allDistinct(const Game& g) {
    std::set<int> seen;
    auto add = [&](const std::vector<Card>& p) {
        for (const auto& c : p) seen.insert(c.rank * 4 + static_cast<int>(c.suit));
    };
    const Layout& l = g.layout();
    add(l.stock); add(l.waste);
    for (const auto& p : l.foundations) add(p);
    for (const auto& p : l.tableau) add(p);
    for (const auto& p : l.cells) add(p);
    add(l.reserve);
    return seen.size() == 52;
}
}  // namespace

TEST_CASE("deck: 52 distinct cards, deterministic per seed") {
    auto a = shuffledDeck(42), b = shuffledDeck(42), c = shuffledDeck(43);
    CHECK(a.size() == 52);
    CHECK(a == b);
    CHECK(a != c);
    std::set<int> ids;
    for (auto& card : a) ids.insert(card.rank * 4 + static_cast<int>(card.suit));
    CHECK(ids.size() == 52);
}

TEST_CASE("klondike deal: 1..7 columns, only the last card face up, 24 in stock") {
    Game g = Game::newKlondike(7, 3);
    for (int i = 0; i < g.columns(); ++i) {
        const auto& p = g.pile(col(i));
        REQUIRE(p.size() == static_cast<size_t>(i + 1));
        for (size_t k = 0; k + 1 < p.size(); ++k) CHECK(!p[k].faceUp);
        CHECK(p.back().faceUp);
    }
    CHECK(g.layout().stock.size() == 24);
    CHECK(g.layout().waste.empty());
    CHECK(allDistinct(g));
}

TEST_CASE("klondike draw 3 and draw 1; unlimited recycling") {
    Game g = Game::newKlondike(1, 3);
    REQUIRE(g.deal());
    CHECK(g.layout().waste.size() == 3);
    CHECK(g.layout().stock.size() == 21);
    for (auto& c : g.layout().waste) CHECK(c.faceUp);

    Game one = Game::newKlondike(1, 1);
    REQUIRE(one.deal());
    CHECK(one.layout().waste.size() == 1);

    // Go round the stock several times: always back to the same order.
    Game r = Game::newKlondike(5, 3);
    const auto originalStock = r.layout().stock;
    for (int pass = 0; pass < 4; ++pass) {
        while (!r.layout().stock.empty()) REQUIRE(r.deal());
        CHECK(r.layout().waste.size() == 24);
        REQUIRE(r.deal());  // recycle
        CHECK(r.layout().waste.empty());
        CHECK(r.layout().stock == originalStock);
    }
}

TEST_CASE("draw 3 fan shows only what is left of the latest draw") {
    Layout l;
    l.waste = {up(5, Suit::Clubs)};  // from an earlier draw
    // Top of the stock is back(): the draw takes Ac, then As, then Ah.
    l.stock = {down(9, Suit::Hearts), down(1, Suit::Hearts), down(1, Suit::Spades), down(1, Suit::Clubs)};
    Game g = Game::withLayout(Variant::Klondike, l, 3);
    REQUIRE(g.deal());
    CHECK(g.layout().wasteFan == 3);
    REQUIRE(g.move(kWaste, 3, fnd(0)));  // Ah up: two of this draw left
    CHECK(g.layout().wasteFan == 2);
    REQUIRE(g.undo());
    CHECK(g.layout().wasteFan == 3);     // undo restores the fan
    REQUIRE(g.move(kWaste, 3, fnd(0)));
    REQUIRE(g.move(kWaste, 2, fnd(1)));  // As up
    CHECK(g.layout().wasteFan == 1);
    REQUIRE(g.move(kWaste, 1, fnd(2)));  // Ac up: the draw is used up, the earlier 5c shows alone
    CHECK(g.layout().wasteFan == 1);
    CHECK(g.layout().waste.size() == 1);
    REQUIRE(g.deal());                   // only the 9h left to draw
    CHECK(g.layout().wasteFan == 1);
    REQUIRE(g.deal());                   // recycle
    CHECK(g.layout().wasteFan == 0);

    // The fan survives saving and loading (on a full 52-card game).
    Game full = Game::newKlondike(3, 3);
    REQUIRE(full.deal());
    Game back = Game::fromJson(full.toJson());
    CHECK(back.layout().wasteFan == 3);
    CHECK(back.layout() == full.layout());
}

TEST_CASE("home rule: Draw 3 to Draw 1 is one way and survives undo") {
    Game g = Game::newKlondike(9, 3);
    CHECK(g.canSwitchToDrawOne());
    CHECK(!g.homeRuleUsed());
    REQUIRE(g.deal());
    REQUIRE(g.switchToDrawOne());
    CHECK(g.drawCount() == 1);
    CHECK(g.homeRuleUsed());
    CHECK(!g.canSwitchToDrawOne());
    CHECK(!g.switchToDrawOne());
    size_t before = g.layout().waste.size();
    REQUIRE(g.deal());
    CHECK(g.layout().waste.size() == before + 1);
    REQUIRE(g.undo());
    REQUIRE(g.undo());
    CHECK(g.drawCount() == 1);  // undo never takes you back to Draw 3

    Game d1 = Game::newKlondike(9, 1);
    CHECK(!d1.canSwitchToDrawOne());
    CHECK(!d1.homeRuleUsed());

    Game sp = Game::newSpiderette(9);
    CHECK(!sp.canSwitchToDrawOne());
}

TEST_CASE("klondike tableau and foundation rules") {
    Layout l;
    l.tableau[0] = {down(5, Suit::Clubs), up(8, Suit::Spades)};
    l.tableau[1] = {up(7, Suit::Hearts)};
    l.tableau[2] = {up(7, Suit::Clubs)};
    l.tableau[3] = {};
    l.tableau[4] = {up(13, Suit::Diamonds), up(12, Suit::Clubs)};
    l.tableau[5] = {up(1, Suit::Hearts)};
    l.tableau[6] = {up(2, Suit::Hearts)};
    Game g = Game::withLayout(Variant::Klondike, l);

    CHECK(g.canMove(col(1), 0, col(0)));    // red 7 on black 8
    CHECK(!g.canMove(col(2), 0, col(0)));   // black 7 on black 8
    CHECK(!g.canMove(col(1), 0, col(3)));   // only a King on an empty column
    CHECK(g.canMove(col(4), 0, col(3)));    // King run onto empty column
    CHECK(g.canMove(col(5), 0, fnd(0)));    // Ace to empty foundation
    CHECK(!g.canMove(col(6), 0, fnd(0)));   // 2 needs the Ace first
    CHECK(!g.canMove(col(4), 0, fnd(0)));   // runs never go to foundations

    REQUIRE(g.move(col(5), 0, fnd(0)));
    CHECK(g.canMove(col(6), 0, fnd(0)));    // 2 of hearts on Ace of hearts
    REQUIRE(g.move(col(6), 0, fnd(0)));
    CHECK(g.canPick(fnd(0), 1));            // top foundation card can come back down
    CHECK(!g.canPick(fnd(0), 0));

    // Moving off a face-down card flips it.
    REQUIRE(g.move(col(0), 1, col(3)) == false);  // 8 is not a King
    REQUIRE(g.move(col(1), 0, col(0)));
    CHECK(g.pile(col(0)).size() == 3);
    CHECK(g.pile(col(1)).empty());
}

TEST_CASE("klondike: moving a run flips the newly exposed card") {
    Layout l;
    l.tableau[0] = {down(4, Suit::Clubs), up(9, Suit::Hearts), up(8, Suit::Spades)};
    l.tableau[1] = {up(10, Suit::Clubs)};
    Game g = Game::withLayout(Variant::Klondike, l);
    REQUIRE(g.canPick(col(0), 1));
    REQUIRE(g.move(col(0), 1, col(1)));
    CHECK(g.pile(col(1)).size() == 3);
    REQUIRE(g.pile(col(0)).size() == 1);
    CHECK(g.pile(col(0)).back().faceUp);
}

TEST_CASE("waste: only the top card can be played") {
    Layout l;
    l.waste = {up(3, Suit::Clubs), up(1, Suit::Spades)};
    Game g = Game::withLayout(Variant::Klondike, l);
    CHECK(g.canPick(kWaste, 1));
    CHECK(!g.canPick(kWaste, 0));
    CHECK(!g.canPick(kStock, 0));
    auto to = g.bestDestination(kWaste, 1);
    REQUIRE(to);
    CHECK(to->kind == PileKind::Foundation);
}

TEST_CASE("spiderette deal and rules") {
    Game g = Game::newSpiderette(11);
    CHECK(g.layout().stock.size() == 24);
    REQUIRE(g.deal());
    CHECK(g.layout().stock.size() == 17);
    for (int i = 0; i < g.columns(); ++i) CHECK(g.pile(col(i)).back().faceUp);
    REQUIRE(g.deal());
    REQUIRE(g.deal());
    CHECK(g.layout().stock.size() == 3);
    REQUIRE(g.deal());  // last deal covers the first three columns
    CHECK(g.layout().stock.empty());
    CHECK(!g.canDeal());
    CHECK(totalCards(g) == 52);
}

TEST_CASE("spiderette: any suit builds, any descending run moves, any card on empty column") {
    Layout l;
    l.tableau[0] = {up(9, Suit::Spades)};
    l.tableau[1] = {up(8, Suit::Spades), up(7, Suit::Hearts)};   // mixed-suit run: moves as one
    l.tableau[2] = {up(8, Suit::Hearts), up(7, Suit::Hearts)};   // same-suit run: moves as one
    l.tableau[3] = {};
    l.tableau[4] = {up(8, Suit::Clubs), up(6, Suit::Clubs)};     // not in sequence: only the 6
    l.stock = {down(2, Suit::Clubs)};
    Game g = Game::withLayout(Variant::Spiderette, l, 1);
    CHECK(g.canPick(col(1), 0));
    CHECK(g.canMove(col(1), 0, col(0)));    // 8-7 (mixed suits) onto the 9
    CHECK(!g.canPick(col(4), 0));
    CHECK(g.canPick(col(4), 1));
    CHECK(g.canPick(col(1), 1));
    CHECK(g.canPick(col(2), 0));
    CHECK(g.canMove(col(2), 0, col(0)));   // 8 of hearts on 9 of spades: any suit
    CHECK(g.canMove(col(1), 1, col(3)));   // any card on an empty column
    CHECK(!g.canMove(col(2), 1, fnd(0)));  // no manual foundation moves
    CHECK(g.dealBlockedByEmptyColumn());
    CHECK(!g.canDeal());
    // Best destination prefers a same-suit target.
    Layout l2;
    l2.tableau[0] = {up(9, Suit::Clubs)};
    l2.tableau[1] = {up(9, Suit::Hearts)};
    l2.tableau[2] = {up(8, Suit::Hearts)};
    Game g2 = Game::withLayout(Variant::Spiderette, l2, 1);
    auto to = g2.bestDestination(col(2), 0);
    REQUIRE(to);
    CHECK(*to == col(1));
}

TEST_CASE("spiderette: a King-to-Ace run of mixed suits is not removed") {
    Layout l;
    for (int r = 13; r >= 2; --r) l.tableau[0].push_back(up(r, Suit::Spades));
    l.tableau[1] = {up(1, Suit::Hearts)};
    Game g = Game::withLayout(Variant::Spiderette, l, 1);
    REQUIRE(g.move(col(1), 0, col(0)));
    CHECK(g.pile(col(0)).size() == 13);   // stays: only a one-suit run goes up
    CHECK(g.pile(fnd(0)).empty());
    CHECK(g.canPick(col(0), 0));          // but the whole run can still be moved
}

TEST_CASE("spiderette: a complete King-to-Ace run is removed automatically and wins count") {
    Layout l;
    for (int r = 13; r >= 2; --r) l.tableau[0].push_back(up(r, Suit::Spades));
    l.tableau[1] = {down(5, Suit::Hearts), up(1, Suit::Spades)};
    Game g = Game::withLayout(Variant::Spiderette, l, 1);
    REQUIRE(g.move(col(1), 1, col(0)));
    CHECK(g.pile(col(0)).empty());
    CHECK(g.pile(fnd(0)).size() == 13);
    CHECK(g.pile(col(1)).back().faceUp);  // exposed card flipped
    CHECK(!g.isWon());
    REQUIRE(g.undo());
    CHECK(g.pile(col(0)).size() == 12);
    CHECK(g.pile(fnd(0)).empty());
}

TEST_CASE("auto finish plays out a solved Klondike") {
    Layout l;
    // All cards face up in two descending alternating... simpler: one card per suit stack.
    for (int s = 0; s < 4; ++s)
        for (int r = 13; r >= 1; --r) l.tableau[static_cast<size_t>(s)].push_back(up(r, static_cast<Suit>(s)));
    Game g = Game::withLayout(Variant::Klondike, l);
    REQUIRE(g.canAutoFinish());
    int steps = 0;
    while (g.autoFinishStep()) ++steps;
    CHECK(steps == 52);
    CHECK(g.isWon());
}

TEST_CASE("save and load round trip, including undo history and the home rule") {
    Game g = Game::newKlondike(123, 3);
    REQUIRE(g.deal());
    REQUIRE(g.switchToDrawOne());
    REQUIRE(g.deal());
    Game back = Game::fromJson(g.toJson());
    CHECK(back.layout() == g.layout());
    CHECK(back.drawCount() == 1);
    CHECK(back.homeRuleUsed());
    CHECK(back.seed() == 123u);
    CHECK(back.canUndo());
    REQUIRE(back.undo());
    REQUIRE(g.undo());
    CHECK(back.layout() == g.layout());

    Game s = Game::newSpiderette(5);
    REQUIRE(s.deal());
    Game sb = Game::fromJson(s.toJson());
    CHECK(sb.variant() == Variant::Spiderette);
    CHECK(sb.layout() == s.layout());

    Game sp = Game::newSpider(77, 2);
    REQUIRE(sp.deal());
    Game spb = Game::fromJson(sp.toJson());
    CHECK(spb.variant() == Variant::Spider);
    CHECK(spb.suits() == 2);
    CHECK(spb.layout() == sp.layout());
    REQUIRE(spb.undo());

    Game dk = Game::newDoubleKlondike(12, 3);
    REQUIRE(dk.deal());
    REQUIRE(dk.switchToDrawOne());
    Game dkb = Game::fromJson(dk.toJson());
    CHECK(dkb.variant() == Variant::DoubleKlondike);
    CHECK(dkb.layout() == dk.layout());
    CHECK(dkb.homeRuleUsed());

    Game dm = Game::newDemon(21, 3);
    REQUIRE(dm.deal());
    Game dmb = Game::fromJson(dm.toJson());
    CHECK(dmb.variant() == Variant::Demon);
    CHECK(dmb.layout() == dm.layout());
    CHECK(dmb.baseRank() == dm.baseRank());

    Game py = Game::newPyramid(8);
    REQUIRE(py.deal());
    Game pyb = Game::fromJson(py.toJson());
    CHECK(pyb.variant() == Variant::Pyramid);
    CHECK(pyb.layout() == py.layout());

    Game tp = Game::newTriPeaks(8);
    REQUIRE(tp.deal());
    Game tpb = Game::fromJson(tp.toJson());
    CHECK(tpb.variant() == Variant::TriPeaks);
    CHECK(tpb.layout() == tp.layout());

    Game gf = Game::newGolf(8);
    REQUIRE(gf.deal());
    Game gfb = Game::fromJson(gf.toJson());
    CHECK(gfb.variant() == Variant::Golf);
    CHECK(gfb.layout() == gf.layout());

    Game fc = Game::newFreeCell(3);
    REQUIRE(fc.move(col(0), static_cast<int>(fc.pile(col(0)).size()) - 1, cell(2)));
    Game fcb = Game::fromJson(fc.toJson());
    CHECK(fcb.variant() == Variant::FreeCell);
    CHECK(fcb.layout() == fc.layout());
    CHECK(fcb.pile(cell(2)).size() == 1u);

    CHECK_THROWS(Game::fromJson("{}"));
    CHECK_THROWS(Game::fromJson("not json"));
}

TEST_CASE("random play never loses or duplicates cards, and undo restores exactly") {
    std::mt19937 rng(2024);
    for (int game = 0; game < 240; ++game) {
        const auto seed = static_cast<uint32_t>(game);
        const int kind = game % 12, round = game / 12;
        Game g = (kind == 1)   ? Game::newSpiderette(seed)
                 : (kind == 2) ? Game::newSpider(seed, 1 + round % 2 * 3)  // 1 or 4 suits
                 : (kind == 3) ? Game::newFreeCell(seed)
                 : (kind == 4) ? Game::newDoubleKlondike(seed, round % 2 ? 3 : 1)
                 : (kind == 5) ? Game::newDemon(seed, round % 2 ? 3 : 1)
                 : (kind == 6) ? Game::newPyramid(seed)
                 : (kind == 7) ? Game::newTriPeaks(seed)
                 : (kind == 8) ? Game::newGolf(seed)
                 : (kind == 9) ? Game::newYukon(seed)
                 : (kind == 10) ? Game::newScorpion(seed, round % 2 ? 3 : 4)
                 : (kind == 11) ? Game::newFortyThieves(seed)
                               : Game::newKlondike(seed, round % 2 ? 3 : 1);
        if (kind == 3) g.setBakersGame(round % 2 == 1);
        if (kind == 10) g.setWasp(round % 3 == 1);
        const auto startIds = cardIds(g);
        for (int step = 0; step < 300; ++step) {
            // Collect every legal action.
            std::vector<std::tuple<PileRef, int, PileRef>> moves;
            std::vector<PileRef> sources = {kWaste};
            for (int i = 0; i < g.columns(); ++i) sources.push_back(col(i));
            for (int i = 0; i < g.foundationCount(); ++i) sources.push_back(fnd(i));
            std::vector<PileRef> dests;
            for (int i = 0; i < g.columns(); ++i) dests.push_back(col(i));
            for (int i = 0; i < g.foundationCount(); ++i) dests.push_back(fnd(i));
            for (int i = 0; i < kFreeCells; ++i) { sources.push_back(cell(i)); dests.push_back(cell(i)); }
            sources.push_back(kReserve);
            dests.push_back(kWaste);
            for (auto src : sources)
                for (int idx = 0; idx < static_cast<int>(g.pile(src).size()); ++idx)
                    if (g.canPick(src, idx))
                        for (auto dst : dests)
                            if (g.canMove(src, idx, dst)) moves.emplace_back(src, idx, dst);
            Layout before = g.layout();
            bool acted = false;
            if (!moves.empty() && (rng() % 3 != 0 || !g.canDeal())) {
                auto [src, idx, dst] = moves[rng() % moves.size()];
                acted = g.move(src, idx, dst);
                REQUIRE(acted);
            } else if (g.canDeal()) {
                acted = g.deal();
                REQUIRE(acted);
            }
            if (!acted) break;
            REQUIRE(totalCards(g) == static_cast<size_t>(g.cardCount()));
            REQUIRE(cardIds(g) == startIds);
            if (g.cardCount() == 52) REQUIRE(allDistinct(g));
            if (rng() % 10 == 0) {  // occasionally undo and redo the check
                REQUIRE(g.undo());
                REQUIRE(g.layout() == before);
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Spider

TEST_CASE("spider deal: 104 cards, 6 in the first four columns and 5 in the rest, 50 in stock") {
    for (int suits : {1, 2, 4}) {
        Game g = Game::newSpider(31, suits);
        CHECK(g.columns() == 10);
        CHECK(g.foundationCount() == 8);
        CHECK(totalCards(g) == 104);
        CHECK(g.layout().stock.size() == 50);
        for (int i = 0; i < 10; ++i) {
            const auto& p = g.pile(col(i));
            REQUIRE(p.size() == (i < 4 ? 6u : 5u));
            for (size_t k = 0; k + 1 < p.size(); ++k) CHECK(!p[k].faceUp);
            CHECK(p.back().faceUp);
        }
        // Suit make-up: 104 / suits of each suit used, 8 of every rank.
        std::multiset<int> bySuit, byRank;
        for (int id : cardIds(g)) { bySuit.insert(id % 4); byRank.insert(id / 4); }
        std::set<int> used(bySuit.begin(), bySuit.end());
        CHECK(used.size() == static_cast<size_t>(suits));
        for (int s : used) CHECK(bySuit.count(s) == static_cast<size_t>(104 / suits));
        for (int r = 1; r <= 13; ++r) CHECK(byRank.count(r) == 8u);
    }
    CHECK(shuffledSpiderDecks(5, 4) == shuffledSpiderDecks(5, 4));
    CHECK(shuffledSpiderDecks(5, 4) != shuffledSpiderDecks(6, 4));
}

TEST_CASE("spider: five deals of one card per column, blocked while a column is empty") {
    Game g = Game::newSpider(8, 4);
    for (int d = 0; d < 5; ++d) {
        REQUIRE(g.canDeal());
        REQUIRE(g.deal());
        for (int i = 0; i < 10; ++i) CHECK(g.pile(col(i)).back().faceUp);
    }
    CHECK(g.layout().stock.empty());
    CHECK(!g.canDeal());

    Layout l;
    for (int i = 0; i < 10; ++i) l.stock.push_back(down(1, Suit::Spades));
    for (int i = 1; i < 10; ++i) l.tableau[static_cast<size_t>(i)] = {up(5, Suit::Hearts)};
    Game e = Game::withLayout(Variant::Spider, l, 1);
    CHECK(e.dealBlockedByEmptyColumn());
    CHECK(!e.canDeal());
}

TEST_CASE("spider: mixed-suit runs move, a full one-suit run is removed, eight win") {
    Layout l;
    // Seven runs already home.
    for (int f = 0; f < 7; ++f)
        for (int r = 13; r >= 1; --r) l.foundations[static_cast<size_t>(f)].push_back(up(r, Suit::Spades));
    // Column 0: King..2 of Spades; column 1: the Ace on a mixed run (3 of Hearts, 2 of Clubs, Ace).
    for (int r = 13; r >= 2; --r) l.tableau[0].push_back(up(r, Suit::Spades));
    l.tableau[1] = {down(9, Suit::Hearts), up(3, Suit::Hearts), up(2, Suit::Clubs), up(1, Suit::Spades)};
    Game g = Game::withLayout(Variant::Spider, l, 1);
    CHECK(g.canPick(col(1), 1));  // 3-2-A mixed suits moves as a unit
    CHECK(!g.canMove(col(1), 1, col(0)));  // a 3 does not go on a 2
    CHECK(!g.canMove(col(1), 3, fnd(7)));  // nothing is moved to a foundation by hand
    REQUIRE(g.move(col(1), 3, col(0)));   // the Ace completes King..Ace of Spades
    CHECK(g.pile(col(0)).empty());
    CHECK(g.pile(fnd(7)).size() == 13u);
    CHECK(g.isWon());
}

// ---------------------------------------------------------------------------------------------
// FreeCell

namespace {
// An otherwise empty FreeCell position: foundations hold everything not placed by the test.
// (Card count is not checked by withLayout; only the rules are exercised.)
Game freeCell(Layout l) { return Game::withLayout(Variant::FreeCell, std::move(l), 1); }
}  // namespace

TEST_CASE("freecell deal: 52 cards face up, 7 in the first four columns and 6 in the rest") {
    for (uint32_t seed = 0; seed < 50; ++seed) {
        Game g = Game::newFreeCell(seed);
        CHECK(g.columns() == 8);
        CHECK(totalCards(g) == 52);
        CHECK(allDistinct(g));
        CHECK(!g.canDeal());
        CHECK(g.layout().stock.empty());
        // Aces (and a 2 on top of its Ace) may already have gone up on their own.
        size_t up = 0;
        for (int f = 0; f < 4; ++f) up += g.pile(fnd(f)).size();
        size_t dealt = 0;
        for (int i = 0; i < 8; ++i) {
            for (const auto& c : g.pile(col(i))) CHECK(c.faceUp);
            dealt += g.pile(col(i)).size();
            CHECK(g.pile(col(i)).size() <= (i < 4 ? 7u : 6u));
        }
        CHECK(dealt + up == 52);
    }
    // Without auto-play the shape is exact: check one deal with no Ace or 2 at a column's foot.
    bool checked = false;
    for (uint32_t seed = 0; seed < 200 && !checked; ++seed) {
        Game g = Game::newFreeCell(seed);
        bool none = true;
        for (int f = 0; f < 4; ++f) none = none && g.pile(fnd(f)).empty();
        if (!none) continue;
        for (int i = 0; i < 8; ++i) CHECK(g.pile(col(i)).size() == (i < 4 ? 7u : 6u));
        checked = true;
    }
    CHECK(checked);
}

TEST_CASE("freecell: free cells hold one card, columns build down in alternating colours") {
    Layout l;
    l.foundations[0] = {up(1, Suit::Clubs)};
    l.tableau[0] = {up(9, Suit::Spades), up(8, Suit::Hearts)};
    l.tableau[1] = {up(7, Suit::Clubs)};
    l.tableau[2] = {up(7, Suit::Diamonds)};
    l.tableau[3] = {up(13, Suit::Hearts), up(5, Suit::Spades)};
    for (int i = 4; i < 8; ++i) l.tableau[static_cast<size_t>(i)] = {up(13, Suit::Spades)};
    Game g = freeCell(l);
    CHECK(g.canMove(col(1), 0, col(0)));   // black 7 on red 8
    CHECK(!g.canMove(col(2), 0, col(0)));  // red 7 on red 8
    REQUIRE(g.move(col(3), 1, cell(0)));
    CHECK(!g.canMove(col(1), 0, cell(0)));  // occupied
    CHECK(g.canMove(col(1), 0, cell(1)));
    CHECK(g.canPick(cell(0), 0));
    CHECK(!g.canPick(fnd(0), 0));  // nothing comes back down from a foundation
    REQUIRE(g.move(col(1), 0, col(0)));
    CHECK(g.pile(col(1)).empty());
    CHECK(g.canMove(cell(0), 0, col(1)));  // any card into an empty column
    REQUIRE(g.undo());  // back to just after the first move
    CHECK(g.pile(cell(0)).size() == 1u);
    CHECK(g.pile(col(1)).size() == 1u);
}

TEST_CASE("freecell: run length is limited by free cells and empty columns") {
    Layout l;
    // A 6-card alternating run in column 0; columns 1..7 hold a King each except as noted.
    l.tableau[0] = {up(13, Suit::Clubs), up(12, Suit::Hearts), up(11, Suit::Spades), up(10, Suit::Hearts),
                    up(9, Suit::Spades), up(8, Suit::Hearts), up(7, Suit::Spades)};
    l.tableau[1] = {up(13, Suit::Clubs), up(12, Suit::Diamonds)};  // the run from the Jack of Spades fits here
    for (int i = 2; i < 8; ++i) l.tableau[static_cast<size_t>(i)] = {up(5, Suit::Diamonds)};
    l.cells = {std::vector<Card>{up(4, Suit::Clubs)}, std::vector<Card>{up(4, Suit::Spades)}, {}, {}};
    Game g = freeCell(l);
    CHECK(g.maxRunLength(col(1)) == 3);  // 2 free cells, no empty column
    CHECK(!g.canPick(col(0), 2));        // J..7 is 5 cards: too many
    CHECK(g.canPick(col(0), 4));
    CHECK(!g.canMove(col(0), 2, col(1)));

    l.tableau[7].clear();  // one empty column doubles it
    Game h = freeCell(l);
    CHECK(h.maxRunLength(col(1)) == 6);
    CHECK(h.canMove(col(0), 2, col(1)));
    CHECK(h.maxRunLength(col(7)) == 3);  // not counting the empty destination itself
    CHECK(!h.canMove(col(0), 2, col(7)));
    CHECK(h.canMove(col(0), 4, col(7)));
    REQUIRE(h.move(col(0), 2, col(1)));
    CHECK(h.pile(col(1)).size() == 7u);
}

TEST_CASE("freecell: safe cards go up by themselves, unsafe ones wait") {
    Layout l;
    l.foundations[0] = {up(1, Suit::Hearts), up(2, Suit::Hearts)};
    l.foundations[1] = {up(1, Suit::Spades)};
    l.tableau[0] = {up(13, Suit::Clubs), up(3, Suit::Hearts)};  // 3H needs both black 2s up first
    l.tableau[1] = {up(13, Suit::Diamonds), up(9, Suit::Clubs)};
    l.tableau[2] = {up(13, Suit::Spades), up(2, Suit::Spades)};
    Game g = freeCell(l);
    REQUIRE(g.move(col(1), 1, cell(0)));  // any move triggers auto-play
    CHECK(g.pile(fnd(1)).size() == 2u);    // 2 of Spades: always safe
    CHECK(g.pile(col(0)).size() == 2u);    // 3 of Hearts: the 2 of Clubs isn't up yet
    CHECK(g.canMove(col(0), 1, fnd(0)));   // but it can still be sent up by hand
    REQUIRE(g.move(col(0), 1, fnd(0)));
    CHECK(g.pile(fnd(0)).size() == 3u);
}

TEST_CASE("freecell: Finish when every column runs high to low, then a win") {
    Layout l;
    for (int f = 0; f < 4; ++f)
        for (int r = 1; r <= 10; ++r) l.foundations[static_cast<size_t>(f)].push_back(up(r, static_cast<Suit>(f)));
    l.tableau[0] = {up(13, Suit::Spades), up(12, Suit::Hearts), up(11, Suit::Spades)};
    l.tableau[1] = {up(13, Suit::Hearts), up(12, Suit::Diamonds)};  // mixed order is fine
    l.tableau[2] = {up(11, Suit::Diamonds)};
    l.tableau[3] = {up(13, Suit::Diamonds), up(12, Suit::Clubs), up(11, Suit::Clubs)};
    l.cells[0] = {up(11, Suit::Hearts)};
    l.cells[1] = {up(13, Suit::Clubs)};
    l.cells[2] = {up(12, Suit::Spades)};
    Game g = freeCell(l);
    REQUIRE(g.canAutoFinish());
    int steps = 0;
    while (g.autoFinishStep()) ++steps;
    CHECK(g.isWon());
    CHECK(steps >= 1);

    Layout bad = l;
    bad.tableau[2] = {up(11, Suit::Diamonds), up(13, Suit::Spades)};  // a King below a Jack
    bad.cells[1].clear();
    CHECK(!freeCell(bad).canAutoFinish());
}

// ---------------------------------------------------------------------------------------------
// Double Klondike

TEST_CASE("double klondike deal: 9 columns of 1..9, 59 in stock, two of every card") {
    Game g = Game::newDoubleKlondike(4, 3);
    CHECK(g.columns() == 9);
    CHECK(g.foundationCount() == 8);
    CHECK(totalCards(g) == 104);
    CHECK(g.layout().stock.size() == 59);
    for (int i = 0; i < 9; ++i) {
        const auto& p = g.pile(col(i));
        REQUIRE(p.size() == static_cast<size_t>(i + 1));
        for (size_t k = 0; k + 1 < p.size(); ++k) CHECK(!p[k].faceUp);
        CHECK(p.back().faceUp);
    }
    std::multiset<int> ids = cardIds(g);
    for (int r = 1; r <= 13; ++r)
        for (int s = 0; s < 4; ++s) CHECK(ids.count(r * 4 + s) == 2u);
    CHECK(g.canSwitchToDrawOne());
    REQUIRE(g.deal());
    CHECK(g.layout().waste.size() == 3u);
}

TEST_CASE("double klondike: two foundations per suit, Kings only into empty columns") {
    Layout l;
    l.tableau[0] = {up(1, Suit::Hearts)};
    l.tableau[1] = {up(1, Suit::Hearts)};
    l.tableau[2] = {up(12, Suit::Spades)};
    Game g = Game::withLayout(Variant::DoubleKlondike, l, 3);
    REQUIRE(g.move(col(0), 0, fnd(0)));
    CHECK(!g.canMove(col(1), 0, fnd(0)));  // that pile already has its Ace
    REQUIRE(g.move(col(1), 0, fnd(5)));    // the second Ace of Hearts starts another
    CHECK(!g.canMove(col(2), 0, col(0)));  // a Queen can't go into an empty column
    CHECK(g.canPick(fnd(5), 0));           // the top foundation card can come back down
}

// ---------------------------------------------------------------------------------------------
// Demon

TEST_CASE("demon deal: 13 in the demon pile, one base card up, four columns, 34 in stock") {
    Game g = Game::newDemon(9, 3);
    CHECK(g.columns() == 4);
    CHECK(totalCards(g) == 52);
    CHECK(allDistinct(g));
    const Layout& l = g.layout();
    REQUIRE(l.reserve.size() == 13u);
    CHECK(l.reserve.back().faceUp);
    for (size_t i = 0; i + 1 < l.reserve.size(); ++i) CHECK(!l.reserve[i].faceUp);
    REQUIRE(l.foundations[0].size() == 1u);
    CHECK(g.baseRank() == l.foundations[0].front().rank);
    for (int c = 0; c < 4; ++c) CHECK(g.pile(col(c)).size() == 1u);
    CHECK(l.stock.size() == 34u);
    CHECK(g.canSwitchToDrawOne());
}

namespace {
// A Demon position with base rank Jack (foundation 0 holds the Jack of Spades).
Game demon(Layout l) {
    l.foundations[0] = {up(11, Suit::Spades)};
    return Game::withLayout(Variant::Demon, std::move(l), 3);
}
}  // namespace

TEST_CASE("demon: foundations start at the base rank and wrap from King to Ace") {
    Layout l;
    l.tableau[0] = {up(11, Suit::Hearts)};
    l.tableau[1] = {up(12, Suit::Spades)};
    l.tableau[2] = {up(10, Suit::Spades)};
    l.tableau[3] = {up(5, Suit::Clubs)};
    l.reserve = {down(2, Suit::Clubs), up(3, Suit::Diamonds)};
    l.waste = {up(13, Suit::Spades)};
    Game g = demon(l);
    CHECK(g.baseRank() == 11);
    CHECK(!g.canMove(col(2), 0, fnd(1)));  // a 10 doesn't start a foundation here
    CHECK(g.canMove(col(0), 0, fnd(1)));   // a Jack does
    REQUIRE(g.move(col(1), 0, fnd(0)));    // Q on J of Spades
    // Column 1 emptied: refilled from the demon pile at once, and the next card turned up.
    CHECK(g.pile(col(1)).size() == 1u);
    CHECK(g.pile(col(1)).back().rank == 3);
    REQUIRE(g.layout().reserve.size() == 1u);
    CHECK(g.layout().reserve.back().faceUp);
    REQUIRE(g.move(kWaste, 0, fnd(0)));    // K on Q
    Layout w = g.layout();
    w.waste = {up(1, Suit::Spades)};
    Game h = Game::withLayout(Variant::Demon, w, 3);
    CHECK(h.canMove(kWaste, 0, fnd(0)));   // Ace on King: wraps round
}

TEST_CASE("demon: columns build down in alternating colours, King on Ace, any run moves") {
    Layout l;
    l.tableau[0] = {up(1, Suit::Hearts)};
    l.tableau[1] = {up(13, Suit::Clubs), up(12, Suit::Diamonds)};
    l.tableau[2] = {up(6, Suit::Spades)};
    l.tableau[3] = {up(7, Suit::Clubs)};
    Game g = demon(l);
    CHECK(g.canMove(col(1), 0, col(0)));   // K-Q onto the Ace (wrap)
    CHECK(!g.canMove(col(2), 0, col(3)));  // black on black
    REQUIRE(g.move(col(1), 0, col(0)));
    CHECK(g.pile(col(0)).size() == 3u);
    // Demon pile empty: the empty column takes any card.
    CHECK(g.pile(col(1)).empty());
    CHECK(g.canMove(col(2), 0, col(1)));
    CHECK(!g.canPick(fnd(0), 0));           // nothing comes back down
}

TEST_CASE("demon: Finish once stock, waste and demon pile are empty") {
    Layout l;
    // Foundations from the Jack: J Q K A ... 9 of each suit up; the four 10s left in columns.
    for (int f = 0; f < 4; ++f)
        for (int k = 0; k < 12; ++k)
            l.foundations[static_cast<size_t>(f)].push_back(up((11 + k - 1) % 13 + 1, static_cast<Suit>(f)));
    for (int c = 0; c < 4; ++c) l.tableau[static_cast<size_t>(c)] = {up(10, static_cast<Suit>(c))};
    Game g = Game::withLayout(Variant::Demon, l, 3);
    CHECK(g.baseRank() == 11);
    REQUIRE(g.canAutoFinish());
    while (g.autoFinishStep()) {
    }
    CHECK(g.isWon());

    Layout notYet = l;
    notYet.reserve = {up(10, Suit::Spades)};
    notYet.tableau[0].clear();
    CHECK(!Game::withLayout(Variant::Demon, notYet, 3).canAutoFinish());
}

// ---------------------------------------------------------------------------------------------
// Pyramid

TEST_CASE("pyramid deal: 28 cards in 7 rows, only the bottom row free, 24 in stock") {
    Game g = Game::newPyramid(3);
    CHECK(totalCards(g) == 52);
    CHECK(allDistinct(g));
    CHECK(g.layout().stock.size() == 24u);
    for (int i = 0; i < 28; ++i) {
        CHECK(g.pile(col(i)).size() == 1u);
        CHECK(g.pyramidFree(i) == (i >= 21));
    }
    CHECK(g.stockPassesLeft() == 2);
}

namespace {
// An otherwise empty pyramid with the given cards at the given places.
Game pyramid(std::vector<std::pair<int, Card>> cards) {
    Layout l;
    for (auto& [i, c] : cards) l.tableau[static_cast<size_t>(i)] = {c};
    return Game::withLayout(Variant::Pyramid, l, 1);
}
}  // namespace

TEST_CASE("pyramid: pairs adding to 13 go out, a King alone, covered cards wait") {
    // Place 15 (row 5) is covered by 21 and 22 (row 6).
    Game g = pyramid({{15, up(13, Suit::Spades)}, {21, up(6, Suit::Hearts)}, {22, up(7, Suit::Clubs)},
                      {23, up(9, Suit::Clubs)}});
    CHECK(!g.canPick(col(15), 0));         // covered
    CHECK(!g.canMove(col(21), 0, col(23)));  // 6 + 9 isn't 13
    REQUIRE(g.move(col(21), 0, col(22)));    // 6 + 7
    CHECK(g.pile(fnd(0)).size() == 2u);
    CHECK(g.pyramidFree(15));
    CHECK(!g.canMove(col(23), 0, fnd(0)));   // only a King goes out alone
    REQUIRE(g.move(col(15), 0, fnd(0)));     // the King
    CHECK(!g.isWon());
    REQUIRE(g.undo());
    CHECK(g.pile(col(15)).size() == 1u);
}

TEST_CASE("pyramid: the draw pile's top card pairs, three passes through the stock, clearing wins") {
    Layout l;
    l.tableau[0] = {up(4, Suit::Hearts)};  // the top of the pyramid: free, as nothing is below it
    l.stock = {down(9, Suit::Spades), down(2, Suit::Clubs)};
    Game g = Game::withLayout(Variant::Pyramid, l, 1);
    REQUIRE(g.deal());  // 2 of Clubs
    CHECK(!g.canMove(kWaste, 0, col(0)));
    REQUIRE(g.deal());  // 9 of Spades
    REQUIRE(g.canMove(kWaste, 1, col(0)));
    CHECK(g.stockPassesLeft() == 2);
    REQUIRE(g.deal());  // stock empty: turn the waste over for pass 2
    CHECK(g.layout().passes == 2);
    REQUIRE(g.deal());
    REQUIRE(g.deal());
    REQUIRE(g.deal());  // pass 3
    REQUIRE(g.deal());
    REQUIRE(g.deal());
    CHECK(!g.canDeal());  // no passes left
    REQUIRE(g.move(kWaste, 1, col(0)));  // 9 + 4
    CHECK(g.isWon());
}

// ---------------------------------------------------------------------------------------------
// TriPeaks

TEST_CASE("tripeaks deal: three peaks of 28, bottom row of ten face up, one card on the waste") {
    Game g = Game::newTriPeaks(4);
    CHECK(totalCards(g) == 52);
    CHECK(allDistinct(g));
    CHECK(g.layout().waste.size() == 1u);
    CHECK(g.layout().stock.size() == 23u);
    for (int i = 0; i < 28; ++i) {
        CHECK(g.pile(col(i)).back().faceUp == (i >= 18));
        CHECK(g.placeFree(i) == (i >= 18));
    }
    // Each place in rows 0-2 is overlapped by exactly two places in the next row.
    for (int i = 0; i < 18; ++i) {
        int row, x2, overlaps = 0;
        Game::placeSpot(Variant::TriPeaks, i, row, x2);
        for (int j = 0; j < 28; ++j) {
            int r2, x;
            Game::placeSpot(Variant::TriPeaks, j, r2, x);
            if (r2 == row + 1 && (x == x2 - 1 || x == x2 + 1)) ++overlaps;
        }
        CHECK(overlaps == 2);
    }
}

TEST_CASE("tripeaks: one rank up or down onto the waste, round the corner, uncovered cards turn over") {
    Layout l;
    // Place 9 (row 2) is overlapped by 18 and 19 (row 3).
    l.tableau[9] = {down(5, Suit::Hearts)};
    l.tableau[18] = {up(13, Suit::Clubs)};
    l.tableau[19] = {up(2, Suit::Spades)};
    l.tableau[20] = {up(9, Suit::Spades)};
    l.waste = {up(1, Suit::Diamonds)};
    l.stock = {down(4, Suit::Clubs)};
    Game g = Game::withLayout(Variant::TriPeaks, l, 1);
    CHECK(!g.canPick(col(9), 0));
    CHECK(!g.canMove(col(20), 0, kWaste));  // 9 on an Ace: no
    REQUIRE(g.move(col(18), 0, kWaste));     // King on Ace: round the corner
    REQUIRE(g.move(col(19), 0, kWaste) == false);  // 2 on a King: no
    CHECK(!g.pile(col(9)).back().faceUp);    // still half covered
    REQUIRE(g.deal());                        // 4 of Clubs from the stock
    CHECK(!g.canDeal());                      // one pass only
    REQUIRE(g.undo());
    REQUIRE(g.undo());
    REQUIRE(g.move(col(19), 0, kWaste));     // 2 on the Ace
    REQUIRE(g.move(col(18), 0, kWaste) == false);  // King on a 2: no
    CHECK(!g.pile(col(9)).back().faceUp);
    Layout w = g.layout();
    w.waste.push_back(up(12, Suit::Hearts));
    Game h = Game::withLayout(Variant::TriPeaks, w, 1);
    REQUIRE(h.move(col(18), 0, kWaste));     // King on a Queen
    CHECK(h.pile(col(9)).back().faceUp);     // uncovered: turned over
    CHECK(h.canPick(col(9), 0));
    CHECK(!h.isWon());
}

TEST_CASE("tripeaks: King and Ace can be set not to be next to each other") {
    Layout l;
    l.tableau[18] = {up(13, Suit::Clubs)};
    l.waste = {up(1, Suit::Diamonds)};
    Game g = Game::withLayout(Variant::TriPeaks, l, 1);
    CHECK(g.canMove(col(18), 0, kWaste));
    g.setKingAceWrap(false);
    CHECK(!g.canMove(col(18), 0, kWaste));

    Settings s;
    s.golfWrap = false;
    CHECK(s.kingAceWrap(Variant::TriPeaks));
    CHECK(!s.kingAceWrap(Variant::Golf));
    s = Settings::fromJson(s.toJson());
    CHECK(!s.golfWrap);
    CHECK(s.triPeaksWrap);

    // Screen and power settings: saved and read back; an unknown idle time falls back to 5.
    CHECK(s.turnScreen == Settings::TurnScreen::Button);
    CHECK(s.idleExitMinutes == 5);
    s.turnScreen = Settings::TurnScreen::WithReader;
    s.idleExitMinutes = 0;
    s = Settings::fromJson(s.toJson());
    CHECK(s.turnScreen == Settings::TurnScreen::WithReader);
    CHECK(s.idleExitMinutes == 0);
    s.idleExitMinutes = 7;
    s = Settings::fromJson(s.toJson());
    CHECK(s.idleExitMinutes == 5);
}

TEST_CASE("tripeaks: clearing the peaks wins") {
    Layout l;
    l.tableau[27] = {up(6, Suit::Hearts)};
    l.waste = {up(7, Suit::Clubs)};
    Game g = Game::withLayout(Variant::TriPeaks, l, 1);
    REQUIRE(g.move(col(27), 0, kWaste));
    CHECK(g.isWon());
}

TEST_CASE("golf deal: seven columns of five face up, one card on the waste, 16 in the stock") {
    Game g = Game::newGolf(4);
    CHECK(totalCards(g) == 52);
    CHECK(allDistinct(g));
    CHECK(g.columns() == 7);
    CHECK(g.foundationCount() == 0);
    CHECK(g.layout().waste.size() == 1u);
    CHECK(g.layout().stock.size() == 16u);
    for (int c = 0; c < 7; ++c) {
        REQUIRE(g.pile(col(c)).size() == 5u);
        for (const auto& card : g.pile(col(c))) CHECK(card.faceUp);
        CHECK(!g.canPick(col(c), 3));  // only the bottom card
        CHECK(g.canPick(col(c), 4));
    }
    CHECK(!g.canPick(kWaste, 0));
}

TEST_CASE("golf: one rank up or down onto the waste; King and Ace next to each other unless turned off") {
    Layout l;
    l.tableau[0] = {up(5, Suit::Hearts), up(13, Suit::Clubs)};
    l.tableau[1] = {up(2, Suit::Spades)};
    l.waste = {up(1, Suit::Diamonds)};
    l.stock = {down(4, Suit::Clubs)};
    Game g = Game::withLayout(Variant::Golf, l, 1);
    CHECK(g.kingAceWrap());                     // on at first
    CHECK(g.canMove(col(0), 1, kWaste));     // King on an Ace: round the corner
    CHECK(!g.canMove(col(0), 0, kWaste));    // not the bottom card
    g.setKingAceWrap(false);
    CHECK(!g.canMove(col(0), 1, kWaste));    // traditional rule: no
    REQUIRE(g.move(col(1), 0, kWaste));       // 2 on the Ace
    CHECK(!g.canMove(col(0), 1, kWaste));    // King on a 2: no
    REQUIRE(g.deal());                        // 4 of Clubs
    CHECK(!g.canDeal());                      // one pass only
    CHECK(!g.canMove(col(0), 1, kWaste));    // King on a 4: no
    REQUIRE(g.undo());
    REQUIRE(g.undo());
    CHECK(g.layout() == l);                   // back to the start
    CHECK(g.withoutHistory().kingAceWrap() == false);

    Layout w;
    w.tableau[0] = {up(13, Suit::Clubs)};
    w.waste = {up(12, Suit::Hearts)};
    Game h = Game::withLayout(Variant::Golf, w, 1);
    h.setKingAceWrap(false);
    CHECK(h.bestDestination(col(0), 0).has_value());
    REQUIRE(h.move(col(0), 0, kWaste));      // King on a Queen
    CHECK(h.isWon());
    CHECK(!g.isWon());
}

TEST_CASE("baker's game: FreeCell built down by suit, and every card that can go up does") {
    Layout l;
    l.tableau[0] = {up(9, Suit::Hearts)};
    l.tableau[1] = {up(8, Suit::Spades), up(8, Suit::Hearts)};
    l.tableau[2] = {up(10, Suit::Hearts), up(9, Suit::Hearts)};
    Game g = Game::withLayout(Variant::FreeCell, l, 1);
    g.setAutoPlay(false);
    CHECK(!g.canMove(col(1), 1, col(0)));     // plain FreeCell: 8h can't go on 9h (both red)...
    g.setBakersGame(true);
    CHECK(g.buildsBySuit());
    CHECK(g.canMove(col(1), 1, col(0)));      // ...in Baker's Game it can
    CHECK(g.canPick(col(2), 0));              // 10h-9h is a run of one suit
    g.setBakersGame(false);
    CHECK(!g.canPick(col(2), 0));             // not alternating colours

    // Auto-play: a 3 goes up once its 2 is up, even with no black 2s up (it can't be needed).
    Layout a;
    a.foundations[0] = {up(1, Suit::Hearts), up(2, Suit::Hearts)};
    a.tableau[0] = {up(9, Suit::Clubs), up(3, Suit::Hearts)};
    a.tableau[1] = {up(5, Suit::Spades)};
    a.tableau[2] = {up(4, Suit::Clubs)};
    Game b = Game::withLayout(Variant::FreeCell, a, 1);
    b.setBakersGame(true);
    REQUIRE(b.move(col(1), 0, col(3)));       // any move triggers auto-play
    CHECK(b.pile(fnd(0)).size() == 3u);
    Game f = Game::withLayout(Variant::FreeCell, a, 1);
    REQUIRE(f.move(col(1), 0, col(3)));
    CHECK(f.pile(fnd(0)).size() == 2u);       // plain FreeCell keeps it: a black 2 could need it
}

TEST_CASE("yukon deal: 52 cards, no stock, columns of 1 and then 6..11 with 5 face up") {
    Game g = Game::newYukon(3);
    CHECK(totalCards(g) == 52);
    CHECK(allDistinct(g));
    CHECK(g.layout().stock.empty());
    CHECK(!g.canDeal());
    for (int c = 0; c < 7; ++c) {
        const auto& p = g.pile(col(c));
        REQUIRE(p.size() == static_cast<size_t>(c == 0 ? 1 : c + 5));
        for (int i = 0; i < static_cast<int>(p.size()); ++i) CHECK(p[static_cast<size_t>(i)].faceUp == (i >= c));
    }
}

TEST_CASE("yukon: any face-up card moves with whatever is on it; Kings only on empty columns") {
    Layout l;
    l.tableau[0] = {down(2, Suit::Clubs), up(7, Suit::Spades), up(3, Suit::Diamonds), up(12, Suit::Clubs)};
    l.tableau[1] = {up(8, Suit::Hearts)};
    l.tableau[2] = {up(13, Suit::Hearts), up(5, Suit::Clubs)};
    Game g = Game::withLayout(Variant::Yukon, l, 1);
    CHECK(!g.canPick(col(0), 0));             // face down
    CHECK(g.canPick(col(0), 1));              // 7s with 3d and Qc on it: out of order, still fine
    REQUIRE(g.move(col(0), 1, col(1)));       // 7s on 8h (alternating colours)
    CHECK(g.pile(col(1)).size() == 4u);
    CHECK(g.pile(col(0)).back().faceUp);      // the 2c turned over
    CHECK(!g.canMove(col(0), 0, col(3)));     // a 2 on an empty column: no
    CHECK(g.canMove(col(2), 0, col(3)));      // a King, with the 5c on it: yes
    CHECK(!g.canAutoFinish());                // the 3d on the 7s: columns not in order
}

TEST_CASE("scorpion deal: 7 columns of 7, three face down in the first four, 3-card stock") {
    Game g = Game::newScorpion(9);
    CHECK(totalCards(g) == 52);
    CHECK(allDistinct(g));
    CHECK(g.layout().stock.size() == 3u);
    for (int c = 0; c < 7; ++c) {
        const auto& p = g.pile(col(c));
        REQUIRE(p.size() == 7u);
        for (int i = 0; i < 7; ++i) CHECK(p[static_cast<size_t>(i)].faceUp == !(c < 4 && i < 3));
    }
    REQUIRE(g.canDeal());
    REQUIRE(g.deal());                        // one card on each of the first three columns
    CHECK(g.pile(col(0)).size() == 8u);
    CHECK(g.pile(col(2)).size() == 8u);
    CHECK(g.pile(col(3)).size() == 7u);
    CHECK(!g.canDeal());
}

TEST_CASE("scorpion II and wasp: three face-down columns; any card on an empty column") {
    Game g = Game::newScorpion(9, 3);
    CHECK(totalCards(g) == 52);
    CHECK(allDistinct(g));
    for (int c = 0; c < 7; ++c)
        for (int i = 0; i < 7; ++i)
            CHECK(g.pile(col(c))[static_cast<size_t>(i)].faceUp == !(c < 3 && i < 3));

    Layout l;
    l.tableau[0] = {up(13, Suit::Hearts)};
    l.tableau[1] = {up(6, Suit::Clubs), up(2, Suit::Hearts)};
    Game s = Game::withLayout(Variant::Scorpion, l, 1);
    CHECK(s.kingsOnlyOnEmpty());
    CHECK(!s.canMove(col(1), 0, col(2)));     // a 6 on an empty column: Kings only...
    s.setWasp(true);
    CHECK(!s.kingsOnlyOnEmpty());
    CHECK(s.canMove(col(1), 0, col(2)));      // ...but any card in Wasp (with the 2h on it)
    REQUIRE(s.move(col(1), 0, col(2)));
    CHECK(s.pile(col(2)).size() == 2u);
    CHECK(s.withoutHistory().wasp());
}

TEST_CASE("scorpion: build by suit, any face-up card moves, King-to-Ace runs come off") {
    Layout l;
    for (int r = 13; r >= 2; --r) l.tableau[0].push_back(up(r, Suit::Spades));  // K..2 of spades
    l.tableau[1] = {up(1, Suit::Spades), up(9, Suit::Hearts)};
    l.tableau[2] = {up(10, Suit::Hearts)};
    l.tableau[3] = {up(10, Suit::Clubs)};
    Game g = Game::withLayout(Variant::Scorpion, l, 1);
    CHECK(!g.canMove(col(1), 1, col(3)));     // 9h on 10c: not the same suit
    CHECK(g.canMove(col(1), 1, col(2)));      // 9h on 10h
    CHECK(g.canMove(col(1), 0, col(0)));      // As (with the 9h on it) onto the 2s
    REQUIRE(g.move(col(1), 0, col(0)));
    // The 9h went along, so the run isn't complete yet.
    CHECK(g.pile(fnd(0)).empty());
    REQUIRE(g.move(col(0), 13, col(2)));      // 9h on 10h: K..A of spades is complete
    CHECK(g.pile(fnd(0)).size() == 13u);
    CHECK(g.pile(col(0)).empty());
}

TEST_CASE("forty thieves deal: two decks, 10 columns of 4 face up, 64 in the stock") {
    Game g = Game::newFortyThieves(2);
    CHECK(totalCards(g) == 104);
    CHECK(g.columns() == 10);
    CHECK(g.foundationCount() == 8);
    CHECK(g.layout().stock.size() == 64u);
    for (int c = 0; c < 10; ++c) {
        REQUIRE(g.pile(col(c)).size() == 4u);
        for (const auto& card : g.pile(col(c))) CHECK(card.faceUp);
    }
    for (int i = 0; i < 64; ++i) REQUIRE(g.deal());
    CHECK(!g.canDeal());                      // one pass only
    CHECK(g.layout().waste.size() == 64u);
}

TEST_CASE("forty thieves: by suit, one card at a time unless empty columns allow more") {
    Layout l;
    l.tableau[0] = {up(9, Suit::Clubs), up(8, Suit::Clubs)};
    l.tableau[1] = {up(10, Suit::Clubs)};
    l.tableau[2] = {up(10, Suit::Hearts)};
    for (int c = 3; c < 10; ++c) l.tableau[static_cast<size_t>(c)] = {up(13, Suit::Diamonds)};
    l.waste = {up(1, Suit::Hearts)};
    l.stock = {down(5, Suit::Spades)};
    Game g = Game::withLayout(Variant::FortyThieves, l, 1);
    CHECK(g.canMove(kWaste, 0, fnd(0)));      // the Ace from the waste goes up
    CHECK(!g.canMove(col(0), 1, col(2)));     // 8c on 10h: no
    CHECK(!g.canPick(col(0), 0));             // two cards, no empty column: one at a time only
    CHECK(g.canMove(col(0), 1, col(1)) == false);  // 8c on 10c: not one lower
    l.tableau[3].clear();                     // with one empty column, a run of two can move
    Game h = Game::withLayout(Variant::FortyThieves, l, 1);
    CHECK(h.canMove(col(0), 0, col(1)));      // 9c-8c onto 10c
    CHECK(h.canMove(col(0), 1, col(3)));      // any card onto an empty column
}

TEST_CASE("freecell: with auto-play off, cards only go up when moved there") {
    Game fresh = Game::newFreeCell(11);
    for (int f = 0; f < 4; ++f) CHECK(fresh.pile(fnd(f)).empty());  // nothing goes up at the deal
    for (int i = 0; i < 8; ++i) CHECK(fresh.pile(col(i)).size() == (i < 4 ? 7u : 6u));

    Layout l;
    l.foundations[0] = {up(1, Suit::Spades)};
    l.tableau[0] = {up(13, Suit::Hearts), up(2, Suit::Spades)};
    l.tableau[1] = {up(13, Suit::Clubs), up(9, Suit::Diamonds)};
    Game g = freeCell(l);
    g.setAutoPlay(false);
    REQUIRE(g.move(col(1), 1, cell(0)));
    CHECK(g.pile(col(0)).size() == 2u);  // the 2 of Spades stays put
    REQUIRE(g.canMove(col(0), 1, fnd(0)));
    REQUIRE(g.move(col(0), 1, fnd(0)));  // ...until sent up (the second tap)
    CHECK(g.pile(fnd(0)).size() == 2u);
    g.setAutoPlay(true);
    Game h = freeCell(l);
    REQUIRE(h.move(col(1), 1, cell(0)));
    CHECK(h.pile(fnd(0)).size() == 2u);  // auto-play on: it goes up by itself
}

TEST_CASE("pyramid: a card can pair with the one card covering it") {
    // Place 15 (row 5) is overlapped by places 21 and 22 (row 6).
    Game g = pyramid({{15, up(12, Suit::Hearts)}, {22, up(1, Suit::Spades)}, {20, up(5, Suit::Clubs)}});
    CHECK(g.canPick(col(15), 0));           // covered only by the Ace, which is free
    CHECK(g.canMove(col(22), 0, col(15)));  // Ace with the Queen under it
    CHECK(g.canMove(col(15), 0, col(22)));  // either way round
    REQUIRE(g.move(col(15), 0, col(22)));
    CHECK(g.pile(col(15)).empty());
    CHECK(g.pile(col(22)).empty());

    // A Jack also on the Queen: the Queen can't go with the Ace.
    Game h = pyramid({{15, up(12, Suit::Hearts)}, {21, up(11, Suit::Clubs)}, {22, up(1, Suit::Spades)}});
    CHECK(!h.canPick(col(15), 0));
    CHECK(!h.canMove(col(22), 0, col(15)));

    // The covered card can't pair with anything other than the card on it.
    Layout l;
    l.tableau[15] = {up(12, Suit::Hearts)};
    l.tableau[22] = {up(3, Suit::Spades)};
    l.waste = {up(1, Suit::Clubs)};
    Game w = Game::withLayout(Variant::Pyramid, l, 1);
    CHECK(w.canPick(col(15), 0));           // pickable (its cover is free)...
    CHECK(!w.canMove(col(15), 0, kWaste));  // ...but not to pair with the waste's Ace
    CHECK(!w.canMove(kWaste, 0, col(15)));
}

TEST_CASE("spider: with mixed runs off, only one-suit runs move together") {
    Layout l;
    l.tableau[0] = {up(9, Suit::Hearts), up(8, Suit::Spades), up(7, Suit::Spades)};
    l.tableau[1] = {up(10, Suit::Clubs)};
    for (Variant v : {Variant::Spiderette, Variant::Spider}) {
        Game g = Game::withLayout(v, l, 1);
        CHECK(g.canPick(col(0), 0));  // default: mixed suits move
        g.setMixedRuns(false);
        CHECK(!g.canPick(col(0), 0));  // 9 of Hearts on top of Spades: not one suit
        CHECK(g.canPick(col(0), 1));   // 8-7 of Spades
        CHECK(g.canMove(col(0), 1, col(0)) == false);
        CHECK(!g.canMove(col(0), 0, col(1)));
        CHECK(g.canPick(col(0), 2));
    }
}
