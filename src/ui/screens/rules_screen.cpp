#include "ui/screens/rules_screen.h"

#include <algorithm>

#include "ui/app.h"

namespace solitaire::ui {

using core::Variant;

std::string RulesScreen::title(Variant v) {
    switch (v) {
        case Variant::Klondike: return "Klondike";
        case Variant::DoubleKlondike: return "Double Klondike";
        case Variant::Spiderette: return "Spiderette";
        case Variant::Spider: return "Spider";
        case Variant::FreeCell: return "FreeCell";
        case Variant::Demon: return "Demon";
        case Variant::Pyramid: return "Pyramid";
        case Variant::TriPeaks: return "TriPeaks";
        case Variant::Golf: return "Golf";
        case Variant::Yukon: return "Yukon";
        case Variant::Scorpion: return "Scorpion";
        case Variant::FortyThieves: return "Forty Thieves";
    }
    return "";
}

std::vector<std::string> RulesScreen::paragraphs(Variant v) {
    const std::string playing =
        "Tap a card to pick it up (with the cards on top of it), then tap where it should go; tap it "
        "again to send it up to its foundation.";
    const std::string pickUp =
        "Tap a card to pick it up (with the cards on top of it), then tap where it should go.";
    const std::string drawPile =
        "Tap the stock to turn over 1 or 3 cards (Draw 1 or 3, set in Settings); only the top card of "
        "the draw pile can be played. Go through the stock as often as you like. In a Draw 3 game, "
        "the Draw 1 button switches to Draw 1 for the rest of that game.";
    switch (v) {
        case Variant::Klondike:
            return {"Goal: build all four foundations (top right) up by suit, from Ace to King.",
                    "Columns build down in alternating colours (a red 6 on a black 7). Any face-up run "
                    "can move together. Only a King, or a run starting with one, can go into an empty "
                    "column.",
                    drawPile,
                    "Once every card is face up and the stock is empty, Finish plays the rest out.",
                    playing};
        case Variant::DoubleKlondike:
            return {"Klondike with two decks (104 cards): nine columns of 1 to 9 cards, and eight "
                    "foundations along the bottom, two for each suit, each built up from Ace to King.",
                    "Columns build down in alternating colours; any face-up run can move together, and "
                    "only a King (or a run starting with one) can go into an empty column.",
                    drawPile, playing};
        case Variant::Spiderette:
            return {"Goal: make four runs from King down to Ace, each all in one suit. A finished run "
                    "goes up to the foundations (bottom left) by itself.",
                    "Columns build down regardless of suit (any 6 on any 7). A run of cards going down "
                    "one at a time moves together: with mixed suits, or only all in one suit if you "
                    "choose \"One suit only\" in Settings. Any card or run can go into an empty column.",
                    "Tap the stock (bottom right) to deal one card onto every column; its number shows "
                    "how many deals are left. You can't deal while a column is empty.",
                    pickUp};
        case Variant::Spider:
            return {"Spiderette with two decks: ten columns (6 cards in the first four, 5 in the rest), "
                    "five deals of ten cards, and eight one-suit runs from King to Ace to make. Played "
                    "with 1, 2 or 4 suits (chosen in Settings for new games).",
                    "Columns build down regardless of suit. A run going down one at a time moves "
                    "together, with mixed suits or (\"One suit only\" in Settings) all in one suit. Any "
                    "card or run can go into an empty column. You can't deal while a column is empty. "
                    "Finished runs go up by themselves.",
                    pickUp};
        case Variant::FreeCell:
            return {"Goal: build all four foundations (top right) up by suit, from Ace to King. Every "
                    "card is dealt face up, so it's all skill.",
                    "Columns build down in alternating colours (or in the same suit, with Baker's Game "
                    "chosen in Settings), and any card can go into an empty column. Each of the four "
                    "free cells (top left) holds one card.",
                    "A run moves together when there's room to move it a card at a time: up to (empty "
                    "free cells + 1) cards, doubled for each empty column other than the one it's going "
                    "to.",
                    "Tap a card, then where it should go; tap it twice to send it up to its "
                    "foundation. With \"Automatically\" in Settings, cards nothing else could need go "
                    "up by themselves. Once every column runs high to low, Finish plays the rest out."};
        case Variant::Yukon:
            return {"Goal: build all four foundations (top right) up by suit, from Ace to King.",
                    "Columns build down in alternating colours. Unlike Klondike, any face-up card can "
                    "be moved, taking every card on top of it along, in order or not. A face-down card "
                    "turns over once it's uncovered.",
                    "Only a King, with whatever is on it, can go into an empty column. There is no "
                    "stock: every card is dealt at the start.",
                    playing,
                    "Once every card is face up and every column runs high to low, Finish plays the "
                    "rest out."};
        case Variant::Scorpion:
            return {"Goal: build four runs from King down to Ace, each in one suit. A finished run "
                    "is taken off to the bottom row; four of them win.",
                    "Columns build down in the same suit. Any face-up card can be moved, taking every "
                    "card on top of it along, in order or not. A face-down card turns over once it's "
                    "uncovered.",
                    "Only a King, with whatever is on it, can go into an empty column (any card, with "
                    "Wasp chosen in Settings).",
                    "Settings can also deal the face-down cards in the first three columns only "
                    "(Scorpion II), for new games.",
                    "The stock (bottom right) holds three cards. Tap it, at any time, to deal one onto "
                    "each of the first three columns.",
                    pickUp};
        case Variant::FortyThieves:
            return {"Goal: build all eight foundations (top right) up by suit, from Ace to King. Two "
                    "decks are used, and every card is dealt face up.",
                    "Columns build down in the same suit, and any card can go into an empty column. "
                    "Cards move one at a time: a run moves together only if it could go card by card "
                    "through empty columns (2 cards with one empty column, 4 with two, and so on).",
                    "Tap the stock (top left) to turn one card onto the waste; its top card can be "
                    "played. The stock is gone through only once.",
                    playing,
                    "Once the stock is used up and every column runs high to low, Finish plays the "
                    "rest out."};
        case Variant::Demon:
            return {"Goal: build all four foundations (top right) up by suit. The first card dealt "
                    "there sets the starting rank for all four (shown on the empty ones), and they go "
                    "round from King to Ace.",
                    "The four columns build down in alternating colours, also going round (a King on an "
                    "Ace), and any run can move together. A column that empties is refilled at once from "
                    "the demon pile (left); once that's used up, any card can go into an empty column.",
                    drawPile, playing};
        case Variant::Pyramid:
            return {"Goal: clear the pyramid.",
                    "Remove cards in pairs that add up to 13: Ace 1, numbers as shown, Jack 11, Queen 12. "
                    "A King is 13 on its own. Only cards with nothing overlapping them can be used, "
                    "except that a card covered by just one card can pair with that card (an Ace lying "
                    "on a Queen).",
                    "Tap the stock (bottom left) to turn over one card at a time; the top card of the "
                    "draw pile can pair with a pyramid card. You can go through the stock three times.",
                    "Tap a card, then its partner, to remove both. Tap a King twice to remove it.",
                    "Undo takes back one move at a time."};
        case Variant::TriPeaks:
            return {"Goal: clear all three peaks.",
                    "Move a card onto the waste (under the peaks, right) if it's one higher or one lower "
                    "than the waste card, whatever the suit. Just tap the card.",
                    "King and Ace count as next to each other at first, so you can go round the corner. "
                    "Choose Not next to each other in Settings to stop at King and Ace.",
                    "Only cards with nothing overlapping them can be played; a face-down card turns "
                    "over once it's uncovered.",
                    "When nothing fits, tap the stock (left) to turn its next card onto the waste; its "
                    "number shows how many cards are left. The stock is gone through only once, so long "
                    "runs from the peaks are the way to win.",
                    "Undo takes back one move at a time."};
        case Variant::Golf:
            return {"Goal: clear all seven columns.",
                    "Only the bottom card of each column can be played. It goes onto the waste (bottom, "
                    "right) if it's one higher or one lower than the waste card, whatever the suit. Just "
                    "tap the column.",
                    "King and Ace count as next to each other at first, so a King can go on an Ace and "
                    "an Ace on a King. Choose Not next to each other in Settings for the traditional "
                    "rule: only a Queen goes on a King, and only a 2 on an Ace.",
                    "When nothing fits, tap the stock (bottom, left) to turn its next card onto the "
                    "waste; its number shows how many cards are left. The stock is gone through only "
                    "once.",
                    "Undo takes back one move at a time."};
    }
    return {};
}

void RulesScreen::draw() {
    Renderer& r = app_.renderer();
    const Theme& t = app_.theme();
    DisplayInfo d = r.info();
    drawHeader(RulesScreen::title(game_), "");

    // Word-wrapped paragraphs, at the text size if they fit, otherwise a little smaller.
    TextStyle st;
    st.align = TextStyle::Align::Left;
    const int m = margin();
    const int width = d.width - 2 * m;
    back_.rect = {0, d.height - t.touchTargetPx - t.mm(3), d.width, t.touchTargetPx};
    back_.label = "Back";
    const int top = headerHeight(false);
    const int limit = back_.rect.y - t.gap;
    r.fillRect({m, top - t.thinLine - t.mm(1), width, t.thinLine}, Gray::Black);
    // Lays the paragraphs out at `size`; draws them if `draw`. Returns the y they end at.
    auto pass = [&](int size, bool draw) {
        st.sizePx = size;
        const int lineH = size * 3 / 2;
        int y = top;
        for (const std::string& para : paragraphs(game_)) {
            std::string line, word;
            auto flush = [&]() {
                if (draw && y + lineH <= limit) r.drawText({m, y, width, lineH}, line, st);
                y += lineH;
                line.clear();
            };
            for (size_t i = 0; i <= para.size(); ++i) {
                if (i == para.size() || para[i] == ' ') {
                    std::string trial = line.empty() ? word : line + " " + word;
                    if (!line.empty() && r.textWidth(trial, st) > width) {
                        flush();
                        line = word;
                    } else {
                        line = trial;
                    }
                    word.clear();
                } else {
                    word += para[i];
                }
            }
            if (!line.empty()) flush();
            y += size / 2;
        }
        return y - size / 2;
    };
    int size = t.textPx;
    while (size > t.smallPx && pass(size, false) > limit) size -= std::max(1, t.textPx / 20);
    pass(size, true);

    back_.draw(r, t);
}

void RulesScreen::onTap(Tap tap) {
    if (back_.hit(tap)) app_.pop();
}

}  // namespace solitaire::ui
