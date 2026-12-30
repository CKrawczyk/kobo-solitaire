#pragma once
// Solitaire rules engine: pure logic, no OS or drawing calls.
//
// Variants:
//   Klondike   - 52 cards, 7 tableau columns (1..7 cards, top face up), 4 foundations built up
//                by suit from Ace, tableau built down in alternating colours, only a King (or a
//                run starting with one) on an empty column. Draw 1 or Draw 3 from the stock,
//                unlimited passes. A Draw 3 game can be switched to Draw 1 at any time (one way:
//                the "home rule"); there is no switching back for that game.
//   Spiderette - one-deck Spider: the same 7-column deal, tableau built down regardless of suit,
//                and any descending run moves as a unit (suits may be mixed); any card or run may
//                go into an empty column. Each stock deal puts one card on every column (the last deal of
//                24 cards covers the first 3 columns) and is not allowed while a column is empty.
//                A complete King-to-Ace run of one suit is removed automatically; four of them
//                win the game.
//   Spider     - two decks (104 cards) in 10 columns: 6 cards in the first four, 5 in the rest,
//                top card face up; the other 50 make five deals of 10. Otherwise the Spiderette
//                rules (same run moves, empty columns, deals). Eight completed runs win. Played
//                with 1, 2 or 4 suits (1 suit: all Spades; 2 suits: Spades and Hearts).
//   Double Klondike - two decks (104 cards): 9 columns of 1..9 cards, 8 foundations (two per
//                suit), the other 59 cards in the stock. Otherwise exactly Klondike (draw mode,
//                unlimited passes, the one-way switch to Draw 1, Finish).
//   Demon      - Canfield. 13 cards in the demon pile (top card face up), one card dealt to the
//                first foundation: its rank starts all four foundations, which build up by suit
//                and wrap round from King to Ace. Four columns of one card each build down in
//                alternating colours, also wrapping (a King on an Ace); any run moves as a unit.
//                A column left empty is refilled straight away from the demon pile; once that is
//                used up, any card may go into an empty column. The other 34 cards are the stock,
//                dealt to the waste 1 or 3 at a time with unlimited passes (Draw 3 to Draw 1
//                switch as in Klondike).
//   Pyramid    - 28 cards face up in a pyramid of 7 rows; a card is free once both cards
//                overlapping it are gone. Remove free cards in pairs adding up to 13 (Jack 11,
//                Queen 12, King 13, so a King goes alone). The other 24 cards are the stock, turned
//                one at a time onto the waste, whose top card pairs too; three passes through the
//                stock. A card covered by only one card, itself free, can pair with that card (an
//                Ace lying on a Queen). Clearing the pyramid wins. Tableau "piles" 0..27 are the pyramid's places
//                (row by row, top first), each holding one card or none; removed cards go to
//                foundation 0.
//   TriPeaks   - 28 cards in three overlapping peaks (rows of 3, 6, 9 and 10 places); only the
//                bottom row starts face up, and a card turns over once nothing overlaps it. One card
//                starts the waste; any free card one rank above or below the waste card goes onto it
//                (King and Ace count as next to each other unless setKingAceWrap(false)). The other
//                23 cards are the stock, turned onto the waste one at a time, with no second pass. Clearing the peaks wins. As in
//                Pyramid, tableau "piles" 0..27 are the places, row by row from the top.
//   Golf       - 35 cards face up in 7 columns of 5; only the bottom card of each column is free.
//                One card starts the waste; a free card one rank above or below the waste card
//                goes onto it (King and Ace next to each other unless setKingAceWrap(false)). The other 16 cards are
//                the stock, turned onto the waste one at a time, with no second pass. Clearing the
//                columns wins.
//   Yukon      - Klondike's 7 columns with no stock: all 52 cards dealt, column 1 one card face
//                up, columns 2..7 holding 1..6 face-down cards under 5 face-up ones. Build down in
//                alternating colours, but any face-up card moves together with everything on top
//                of it, in order or not. Only a King (with whatever is on it) on an empty column.
//                4 foundations up by suit from Ace.
//   Scorpion   - 7 columns of 7 (the first four with 3 cards face down), 3 cards kept back as a
//                stock, dealt one each onto the first three columns at any time. Build down in
//                the same suit; any face-up card moves with everything on top of it, as in Yukon;
//                only a King (with what's on it) on an empty column. A King-to-Ace run of one suit
//                is removed, as in Spider; four of them win. Variations: newScorpion(seed, 3) puts
//                the face-down cards in the first three columns only (Scorpion II); setWasp(true)
//                lets any card (with what's on it) go on an empty column (Wasp).
//   Forty Thieves - two decks: 10 columns of 4 cards, all face up; 8 foundations up by suit from
//                Ace. Build down in the same suit, one card at a time (a run moves only if it could
//                go card by card through empty columns); any card on an empty column. The other
//                64 cards are the stock, turned onto the waste one at a time, one pass only.
//   FreeCell   - all 52 cards face up in 8 columns (7 cards in the first four, 6 in the rest), 4
//                free cells holding one card each, 4 foundations built up by suit from Ace. Build
//                down in alternating colours; any card may go into an empty column. A run moves
//                as a unit if there is room to move it one card at a time: up to (free cells + 1)
//                x 2^(empty columns) cards, not counting the destination column. Cards that can't
//                be needed any more go to the foundations automatically after each move, if
//                setAutoPlay(true) (the default; the app sets it from the player's setting).
//                With setBakersGame(true), build down in the same suit instead (Baker's Game).
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace solitaire::core {

enum class Suit : uint8_t { Spades = 0, Hearts = 1, Diamonds = 2, Clubs = 3 };
inline bool isRed(Suit s) { return s == Suit::Hearts || s == Suit::Diamonds; }

struct Card {
    uint8_t rank = 1;  // 1 = Ace ... 11 = Jack, 12 = Queen, 13 = King
    Suit suit = Suit::Spades;
    bool faceUp = false;
    bool operator==(const Card& o) const {
        return rank == o.rank && suit == o.suit && faceUp == o.faceUp;
    }
};

enum class Variant {
    Klondike, Spiderette, Spider, FreeCell, DoubleKlondike, Demon, Pyramid, TriPeaks, Golf,
    Yukon, Scorpion, FortyThieves
};
// Games laid out as 28 single-card places that overlap (Pyramid, TriPeaks).
inline bool usesPlaces(Variant v) { return v == Variant::Pyramid || v == Variant::TriPeaks; }
// Games where cards are played from the layout onto the waste, one rank either side (TriPeaks, Golf).
inline bool playsToWaste(Variant v) { return v == Variant::TriPeaks || v == Variant::Golf; }
// Spiderette and Spider share their rules.
inline bool isSpiderFamily(Variant v) { return v == Variant::Spiderette || v == Variant::Spider; }
// Klondike and Double Klondike share theirs.
inline bool isKlondikeFamily(Variant v) { return v == Variant::Klondike || v == Variant::DoubleKlondike; }
// Games dealt from a stock to a waste pile (with Draw 1 / Draw 3).
inline bool usesWaste(Variant v) { return isKlondikeFamily(v) || v == Variant::Demon; }
// Those, and Forty Thieves (one card at a time, one pass): a stock and a waste on the top row.
inline bool dealsToWaste(Variant v) { return usesWaste(v) || v == Variant::FortyThieves; }
// Games where finished King-to-Ace runs of a suit are taken off (Spiderette, Spider, Scorpion).
inline bool collectsRuns(Variant v) { return isSpiderFamily(v) || v == Variant::Scorpion; }
// Games where any face-up card moves with everything on it, in order or not (Yukon, Scorpion).
inline bool movesAnyFaceUp(Variant v) { return v == Variant::Yukon || v == Variant::Scorpion; }
// Games where only a King (or a pile starting with one) may go on an empty column.
inline bool kingsOnEmpty(Variant v) { return isKlondikeFamily(v) || movesAnyFaceUp(v); }
enum class PileKind : uint8_t { Stock, Waste, Foundation, Tableau, Cell, Reserve };

struct PileRef {
    PileKind kind = PileKind::Tableau;
    int index = 0;  // foundation 0..3 (Spider 0..7), tableau 0..6 (Spider 0..9, FreeCell 0..7),
                    // free cell 0..3; 0 for stock/waste
    bool operator==(const PileRef& o) const { return kind == o.kind && index == o.index; }
    bool operator!=(const PileRef& o) const { return !(*this == o); }
};

// Largest layout (Spider). Klondike and Spiderette use the first 7 columns and 4 foundations;
// the rest stay empty.
constexpr int kMaxColumns = 28;  // Pyramid's 28 places; the most real columns is 10 (Spider)
constexpr int kPyramidPasses = 3;
constexpr int kMaxFoundations = 8;
constexpr int kFreeCells = 4;

// Everything a move can change; an undo restores one of these.
struct Layout {
    std::vector<Card> stock;  // back() is the top card
    std::vector<Card> waste;  // back() is the top (playable) card
    std::array<std::vector<Card>, kMaxFoundations> foundations;
    std::array<std::vector<Card>, kMaxColumns> tableau;  // back() is the bottom-most, exposed card
    std::array<std::vector<Card>, kFreeCells> cells;     // FreeCell: at most one card each
    std::vector<Card> reserve;  // Demon's demon pile; back() is the (face-up) top card
    int moves = 0;
    // Klondike Draw 3: how many cards from the latest draw are still on the waste (shown fanned,
    // like Kobo's game, so you can see how many of that draw you have played). 0 after recycling.
    int wasteFan = 0;
    int passes = 1;  // Pyramid: how many times the stock has been gone through (this pass included)
    bool operator==(const Layout& o) const {
        return stock == o.stock && waste == o.waste && foundations == o.foundations &&
               tableau == o.tableau && cells == o.cells && reserve == o.reserve && passes == o.passes && moves == o.moves && wasteFan == o.wasteFan;
    }
};

class Game {
public:
    Game() = default;  // an empty Klondike layout; use the factories below
    static Game newKlondike(uint32_t seed, int drawCount);  // drawCount 1 or 3
    static Game newSpiderette(uint32_t seed);
    static Game newSpider(uint32_t seed, int suits);  // suits 1, 2 or 4
    static Game newFreeCell(uint32_t seed);
    static Game newDoubleKlondike(uint32_t seed, int drawCount);  // drawCount 1 or 3
    static Game newDemon(uint32_t seed, int drawCount);           // drawCount 1 or 3
    static Game newPyramid(uint32_t seed);
    static Game newTriPeaks(uint32_t seed);
    static Game newGolf(uint32_t seed);
    static Game newYukon(uint32_t seed);
    static Game newScorpion(uint32_t seed, int downColumns = 4);
    static Game newFortyThieves(uint32_t seed);
    // A game in a given position (tests and tools). Card count is not checked here.
    static Game withLayout(Variant v, Layout l, int drawCount = 3);

    Variant variant() const { return variant_; }
    uint32_t seed() const { return seed_; }
    const Layout& layout() const { return layout_; }
    const std::vector<Card>& pile(PileRef p) const;
    int moves() const { return layout_.moves; }
    int columns() const {
        switch (variant_) {
            case Variant::Spider:
            case Variant::FortyThieves: return 10;
            case Variant::DoubleKlondike: return 9;
            case Variant::FreeCell: return 8;
            case Variant::Demon: return 4;
            case Variant::Pyramid:
            case Variant::TriPeaks: return 28;
            default: return 7;
        }
    }
    int foundationCount() const {
        if (variant_ == Variant::Pyramid) return 1;
        if (playsToWaste(variant_)) return 0;  // cards go to the waste
        return (variant_ == Variant::Spider || variant_ == Variant::DoubleKlondike ||
                variant_ == Variant::FortyThieves) ? 8 : 4;
    }
    int cardCount() const { return foundationCount() == 8 ? 104 : 52; }
    // The rank every foundation starts from: Ace, or in Demon the rank of the card dealt up.
    int baseRank() const;
    // Pyramid / TriPeaks: whether place `i` (0..27) holds a card that nothing overlaps.
    bool pyramidFree(int i) const { return placeFree(i); }
    bool placeFree(int i) const;
    // Pyramid / TriPeaks: the occupied places overlapping place `i`.
    std::vector<int> cardsOver(int i) const;
    // FreeCell: send cards nothing could need up to the foundations after each move.
    void setAutoPlay(bool on) { autoPlay_ = on; }
    // FreeCell: build down in the same suit (Baker's Game) instead of alternating colours.
    void setBakersGame(bool on) { bakersGame_ = on; }
    // Scorpion: any card, not just a King, may go on an empty column (Wasp).
    void setWasp(bool on) { wasp_ = on; }
    bool wasp() const { return wasp_; }
    // Whether only a King (or a pile starting with one) may go on an empty column.
    bool kingsOnlyOnEmpty() const { return kingsOnEmpty(variant_) && !(variant_ == Variant::Scorpion && wasp_); }
    bool bakersGame() const { return bakersGame_; }
    // Whether columns are built down in the same suit (Scorpion, Forty Thieves, Baker's Game).
    bool buildsBySuit() const {
        return variant_ == Variant::Scorpion || variant_ == Variant::FortyThieves ||
               (variant_ == Variant::FreeCell && bakersGame_);
    }
    // Spiderette / Spider: any descending run moves as a unit (true, the default), or only runs
    // all in one suit (false, the traditional rule). The app sets it from the player's setting.
    void setMixedRuns(bool on) { mixedRuns_ = on; }
    // TriPeaks, Golf: whether King and Ace count as next to each other (a King on an Ace, an Ace
    // on a King).
    void setKingAceWrap(bool on) { kingAceWrap_ = on; }
    bool kingAceWrap() const { return kingAceWrap_; }
    bool mixedRuns() const { return mixedRuns_; }
    bool autoPlay() const { return autoPlay_; }
    // Where place `i` sits: its row (0 = top) and its x position in half card-widths.
    static void placeSpot(Variant v, int i, int& row, int& x2);
    static int placeRows(Variant v) { return v == Variant::TriPeaks ? 4 : 7; }
    int stockPassesLeft() const { return variant_ == Variant::Pyramid ? kPyramidPasses - layout_.passes : 0; }
    int suits() const { return suits_; }  // Spider: 1, 2 or 4; otherwise 4

    // --- Klondike draw mode and the one-way home rule ---
    int drawCount() const { return drawCount_; }
    bool startedAsDrawThree() const { return startedDrawThree_; }
    bool homeRuleUsed() const { return startedDrawThree_ && drawCount_ == 1; }
    bool canSwitchToDrawOne() const { return usesWaste(variant_) && drawCount_ == 3; }
    bool switchToDrawOne();  // not undoable, by design

    // --- stock ---
    bool canDeal() const;  // Klondike: draw or recycle; Spiderette: a deal is allowed
    bool deal();           // tap on the stock
    // Spiderette and Spider: true when the stock has cards but a column is empty.
    bool dealBlockedByEmptyColumn() const;

    // --- moving cards ---
    // Whether the card at `index` of `from` (and every card on top of it) can be picked up.
    bool canPick(PileRef from, int index) const;
    bool canMove(PileRef from, int index, PileRef to) const;
    bool move(PileRef from, int index, PileRef to);
    // The most useful legal destination for a picked-up card or run, if any.
    std::optional<PileRef> bestDestination(PileRef from, int index) const;

    // --- end of game ---
    bool isWon() const;
    // Klondike: everything is face up and the stock is empty, so the rest is mechanical.
    // FreeCell: every column is in descending order, so the rest is mechanical too.
    bool canAutoFinish() const;
    bool autoFinishStep();  // moves one card to a foundation; false when none can move

    // FreeCell, Forty Thieves: the most cards that can move together onto `to` (one at a time via
    // free cells and empty columns).
    int maxRunLength(PileRef to) const;

    // --- undo ---
    bool canUndo() const { return !history_.empty(); }
    // A copy without the undo history (cheap: for comparing what a move does, in the test tools).
    Game withoutHistory() const {
        Game g;
        g.variant_ = variant_; g.seed_ = seed_; g.drawCount_ = drawCount_;
        g.startedDrawThree_ = startedDrawThree_; g.suits_ = suits_; g.autoPlay_ = autoPlay_;
        g.mixedRuns_ = mixedRuns_; g.kingAceWrap_ = kingAceWrap_; g.bakersGame_ = bakersGame_; g.wasp_ = wasp_;
        g.layout_ = layout_;
        return g;
    }
    bool undo();

    // --- persistence ---
    std::string toJson() const;
    static Game fromJson(const std::string& text);  // throws std::exception on bad input

    static constexpr size_t kMaxUndo = 500;

private:
    std::vector<Card>& pileMut(PileRef p);
    void pushHistory();
    void flipExposed();
    void collectCompletedRuns();  // Spiderette and Spider
    void autoPlaySafe();          // FreeCell
    // Pyramid: place `i` can be used together with `partner`: free, or covered by the partner alone.
    bool freeOrUnder(int i, PileRef partner) const;
    void fillFromReserve();       // Demon
    // `higher` is one rank above `lower` (in Demon, a King is one below an Ace).
    bool follows(int lower, int higher) const;
    bool runIsMovable(const std::vector<Card>& cards, int index) const;
    bool fitsOnTableau(const Card& moving, const std::vector<Card>& dest) const;

    Variant variant_ = Variant::Klondike;
    uint32_t seed_ = 0;
    int drawCount_ = 3;
    bool startedDrawThree_ = true;
    int suits_ = 4;
    bool autoPlay_ = true;
    bool mixedRuns_ = true;
    bool kingAceWrap_ = true;
    bool bakersGame_ = false;
    bool wasp_ = false;
    Layout layout_;
    std::vector<Layout> history_;
};

// Deterministic shuffle (identical on every compiler/library, so a seed always means the same deal).
std::vector<Card> shuffledDeck(uint32_t seed);
// Spider's two decks: 104 cards in `suits` suits (1, 2 or 4), shuffled the same way.
std::vector<Card> shuffledSpiderDecks(uint32_t seed, int suits);

std::string rankLabel(int rank);  // "A", "2".."10", "J", "Q", "K"
// "Klondike, Draw 3", "Klondike, Draw 3 then Draw 1", "Spiderette", "Spider, 2 suits", ...
std::string describeGame(const Game& g);

}  // namespace solitaire::core
