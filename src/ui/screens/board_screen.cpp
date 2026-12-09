#include "ui/screens/board_screen.h"

#include <algorithm>
#include <ctime>
#include <string>

#include "ui/app.h"
#include "ui/screens/settings_screen.h"

namespace solitaire::ui {

using core::PileKind;
using core::PileRef;
using core::Variant;

namespace {
Rect inflate(Rect r, int by) { return {r.x - by, r.y - by, r.w + 2 * by, r.h + 2 * by}; }
}  // namespace

BoardScreen::BoardScreen(App& app)
    : Screen(app), view_(computeGeometry(app.renderer().info(), app.theme(), BoardView::gridColumns(app.game()))) {}

Rect BoardScreen::statusArea() const {
    const BoardGeometry& g = view_.geometry();
    return {0, 0, g.width, g.statusY + g.statusH};
}

namespace {
// "7:34 AM", as Kobo's own status bar shows it.
std::string clockText() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    char buf[16];
    std::strftime(buf, sizeof buf, "%I:%M %p", &local);
    std::string s = buf;
    if (!s.empty() && s[0] == '0') s.erase(0, 1);
    return s;
}
}  // namespace

std::string BoardScreen::statusText() {
    BatteryStatus b = app_.battery();
    std::string s = clockText() + "|";
    if (b.percent >= 0) s += (b.charging ? "Charging  " : "") + std::to_string(b.percent) + "%";
    return s;
}

void BoardScreen::drawStatus(Renderer& r, const Theme& t) {
    const BoardGeometry& g = view_.geometry();
    shownStatus_ = statusText();
    const size_t bar = shownStatus_.find('|');
    const std::string clock = shownStatus_.substr(0, bar), battery = shownStatus_.substr(bar + 1);
    TextStyle st;
    st.sizePx = t.smallPx;
    st.shade = Gray::Dark;
    st.align = TextStyle::Align::Left;
    r.drawText({g.margin, g.statusY, g.width / 2, g.statusH}, clock, st);
    if (battery.empty()) return;
    // A small battery: outline, tip, and a fill for the level; the percentage to its left.
    BatteryStatus b = app_.battery();
    const int ih = g.statusH * 55 / 100, iw = ih * 2, tip = std::max(2, ih / 5);
    const int ix = g.width - g.margin - iw - tip, iy = g.statusY + (g.statusH - ih) / 2;
    const int line = std::max(2, t.thinLine);
    r.fillRect({ix, iy, iw, ih}, Gray::Dark);
    r.fillRect({ix + line, iy + line, iw - 2 * line, ih - 2 * line}, Gray::White);
    r.fillRect({ix + iw, iy + ih / 4, tip, ih / 2}, Gray::Dark);
    const int inner = iw - 4 * line;
    r.fillRect({ix + 2 * line, iy + 2 * line, inner * std::max(0, b.percent) / 100, ih - 4 * line}, Gray::Dark);
    st.align = TextStyle::Align::Right;
    r.drawText({g.width / 2, g.statusY, ix - t.gap - g.width / 2, g.statusH}, battery, st);
}

void BoardScreen::onTick(uint32_t) {
    if (statusText() == shownStatus_) return;
    draw();
    app_.renderer().flushPartial(statusArea());
}

Rect BoardScreen::barArea() const {
    const BoardGeometry& g = view_.geometry();
    return {0, 0, g.width, g.barY + g.barH + g.margin / 2};
}

void BoardScreen::layoutBar() {
    const BoardGeometry& g = view_.geometry();
    const Theme& t = app_.theme();
    const core::Game& game = app_.game();
    const int slots = 6;
    const int w = (g.width - 2 * g.margin - (slots - 1) * g.gap) / slots;
    auto slot = [&](int i) { return Rect{g.margin + i * (w + g.gap), g.barY, w, g.barH}; };
    exit_.rect = slot(0);
    exit_.label = "Exit";
    new_.rect = slot(1);
    new_.label = "New";
    undo_.rect = slot(2);
    undo_.label = "Undo";
    undo_.enabled = game.canUndo();
    settings_.rect = slot(3);
    settings_.label = "Settings";
    extra_.rect = slot(4);
    if (game.canAutoFinish()) {
        extra_.label = "Finish";
        extra_.enabled = true;
    } else if (game.canSwitchToDrawOne()) {
        extra_.label = "Draw 1";
        extra_.enabled = true;
    } else {
        extra_.label = "";
        extra_.enabled = false;
    }
    // With no Draw 1 / Finish button, the status text gets that space too ("Spider 4 suits").
    status_ = extra_.label.empty() ? slot(4).unite(slot(5)) : slot(5);
    for (Button* b : {&exit_, &new_, &undo_, &settings_, &extra_}) b->textPx = t.textPx * 8 / 10;
}

void BoardScreen::drawBar(Renderer& r, const Theme& t) {
    layoutBar();
    exit_.draw(r, t);
    new_.draw(r, t);
    undo_.draw(r, t);
    settings_.draw(r, t);
    if (!extra_.label.empty()) extra_.draw(r, t);

    const core::Game& game = app_.game();
    std::string mode = game.variant() == Variant::Spiderette ? "Spiderette"
                       : game.variant() == Variant::FreeCell ? "FreeCell"
                       : game.variant() == Variant::Pyramid  ? "Pyramid"
                       : game.variant() == Variant::TriPeaks ? "TriPeaks"
                       : game.variant() == Variant::Spider
                           ? "Spider " + std::to_string(game.suits()) + (game.suits() == 1 ? " suit" : " suits")
                       : game.drawCount() == 3 ? "Draw 3"
                                               : "Draw 1";
    Label top, bottom;
    top.rect = {status_.x, status_.y, status_.w, status_.h / 2};
    top.text = mode;
    top.sizePx = t.smallPx;
    top.bold = true;
    bottom.rect = {status_.x, status_.y + status_.h / 2, status_.w, status_.h / 2};
    bottom.text = std::to_string(game.moves()) + (game.moves() == 1 ? " move" : " moves");
    if (game.variant() == Variant::Pyramid)
        bottom.text = "Pass " + std::to_string(game.layout().passes) + " of " + std::to_string(core::kPyramidPasses);
    bottom.sizePx = t.smallPx;
    top.draw(r, t);
    bottom.draw(r, t);
}

void BoardScreen::draw() {
    Renderer& r = app_.renderer();
    const Theme& t = app_.theme();
    DisplayInfo d = r.info();
    if (view_.geometry().width != d.width || view_.geometry().height != d.height)  // the screen turned
        view_ = BoardView(computeGeometry(d, t, BoardView::gridColumns(app_.game())));
    r.fillRect({0, 0, d.width, d.height}, Gray::White);
    drawStatus(r, t);
    drawBar(r, t);
    view_.draw(r, t, app_.game(), selection_);
    if (dialog_) {
        dialog_->layout(t, d);
        dialog_->draw(r, t);
    }
}

void BoardScreen::refresh(Rect dirty) {
    draw();
    app_.renderer().flushPartial(dirty);
}

void BoardScreen::select(std::optional<BoardHit> hit) {
    Rect dirty{};
    const int pad = app_.theme().mm(1.5);
    if (selection_) dirty = dirty.unite(inflate(view_.pileArea(app_.game(), selection_->pile), pad));
    if (hit) dirty = dirty.unite(inflate(view_.pileArea(app_.game(), hit->pile), pad));
    selection_ = hit;
    if (dirty.w > 0) refresh(dirty);
}

void BoardScreen::openDialog(Ask kind) {
    ask_ = kind;
    const core::Game& g = app_.game();
    const Rect previous = dialog_ ? dialog_->box() : Rect{};
    switch (kind) {
        case Ask::PickGame: {
            const core::Settings& s = app_.settings();
            const bool inProgress = g.moves() > 0 && !g.isWon();
            dialog_ = Dialog::choice(
                "New game", inProgress ? "This game will be lost." : "",
                {s.klondikeDraw == 1 ? "Klondike (Draw 1)" : "Klondike (Draw 3)",
                 s.klondikeDraw == 1 ? "Double Klondike (Draw 1)" : "Double Klondike (Draw 3)", "Spiderette",
                 "Spider (" + std::to_string(s.spiderSuits) + (s.spiderSuits == 1 ? " suit)" : " suits)"),
                 "FreeCell", s.klondikeDraw == 1 ? "Demon (Draw 1)" : "Demon (Draw 3)", "Pyramid", "TriPeaks",
                 "Cancel"});
            break;
        }
        case Ask::DrawOne:
            dialog_ = Dialog::confirm("Switch to Draw 1?",
                                      "You can't switch back to Draw 3\nfor this game.", "Cancel",
                                      "Switch");
            break;
        case Ask::CantDeal:
            dialog_ = Dialog::info("Can't deal yet", "Put a card in every empty\ncolumn first.", "OK");
            break;
        case Ask::Won: {
            std::string how = core::describeGame(g);
            dialog_ = Dialog::confirm("You won!",
                                      how + "\n" + std::to_string(g.moves()) + " moves", "Exit",
                                      "New game");
            break;
        }
        case Ask::None: dialog_.reset(); return;
    }
    draw();
    app_.renderer().flushPartial(dialog_->box().unite(previous));
}

void BoardScreen::afterChange(Rect dirty) {
    app_.saveGame();
    const int pad = app_.theme().mm(1.5);
    dirty = inflate(dirty, pad).unite(barArea());
    if (app_.game().isWon()) {
        draw();
        app_.renderer().flushFull();
        openDialog(Ask::Won);
        return;
    }
    refresh(dirty);
}

bool BoardScreen::doMove(PileRef from, int index, PileRef to) {
    core::Game& game = app_.game();
    if (!game.move(from, index, to)) return false;
    selection_.reset();
    Rect dirty = view_.pileArea(game, from).unite(view_.pileArea(game, to));
    if (core::isSpiderFamily(game.variant())) {  // a finished run may have gone to the bottom row
        const BoardGeometry& g = view_.geometry();
        dirty = dirty.unite({0, g.bottomRowY, g.width, g.cardH});
    } else if (game.variant() == Variant::FreeCell || game.variant() == Variant::Demon ||
               game.variant() == Variant::TriPeaks) {  // TriPeaks: uncovered cards turn over
        // FreeCell: cards may have gone up from anywhere. Demon: the demon pile may refill a column.
        const BoardGeometry& g = view_.geometry();
        dirty = dirty.unite({0, g.topY, g.width, g.bottom - g.topY});
    }
    afterChange(dirty);
    return true;
}

void BoardScreen::autoFinish() {
    core::Game& game = app_.game();
    selection_.reset();
    while (game.autoFinishStep()) {
    }
    afterChange({0, 0, view_.geometry().width, view_.geometry().height});
}

void BoardScreen::onTap(Tap tap) {
    core::Game& game = app_.game();

    if (dialog_) {
        int b = dialog_->hitButton(tap);
        if (b < 0) return;  // modal
        Ask kind = ask_;
        dialog_.reset();
        ask_ = Ask::None;
        switch (kind) {
            case Ask::PickGame: {
                static const Variant games[] = {Variant::Klondike, Variant::DoubleKlondike,
                                                Variant::Spiderette, Variant::Spider, Variant::FreeCell,
                                                Variant::Demon, Variant::Pyramid, Variant::TriPeaks};
                if (b < 8) {
                    app_.startNewGame(games[b]);
                    app_.showBoard();  // replaces this screen; nothing below may touch members
                    return;
                }
                break;  // Cancel
            }
            case Ask::DrawOne:
                if (b == 1) {
                    game.switchToDrawOne();
                    app_.saveGame();
                }
                break;
            case Ask::Won:
                if (b == 1) openDialog(Ask::PickGame);
                else app_.requestExit();
                return;
            case Ask::CantDeal:
            case Ask::None: break;
        }
        draw();
        app_.renderer().flushFull();
        return;
    }

    // Button bar.
    if (exit_.hit(tap)) {
        app_.saveGame();
        app_.requestExit();
        return;
    }
    if (new_.hit(tap)) { openDialog(Ask::PickGame); return; }
    if (settings_.hit(tap)) {
        selection_.reset();
        app_.push(std::make_unique<SettingsScreen>(app_, game.variant()));
        return;
    }
    if (undo_.hit(tap)) {
        if (game.undo()) {
            selection_.reset();
            afterChange({0, 0, view_.geometry().width, view_.geometry().height});
        }
        return;
    }
    if (extra_.hit(tap)) {
        if (game.canAutoFinish()) autoFinish();
        else if (game.canSwitchToDrawOne()) openDialog(Ask::DrawOne);
        return;
    }

    // The board.
    std::optional<BoardHit> hit = view_.hit(game, {tap.x, tap.y});
    if (!hit) { if (selection_) select(std::nullopt); return; }

    if (hit->pile.kind == PileKind::Stock) {
        selection_.reset();
        if (game.canDeal()) {
            game.deal();
            const BoardGeometry& g = view_.geometry();
            Rect dirty = core::usesWaste(game.variant())
                             ? Rect{0, g.topY, g.width, g.cardH}
                             : Rect{0, g.topY, g.width, g.bottom - g.topY};  // columns and bottom row
            afterChange(dirty);
        } else if (game.dealBlockedByEmptyColumn()) {
            openDialog(Ask::CantDeal);
        }
        return;
    }

    // TriPeaks has only one place for a card to go: a tap on a card that fits moves it there.
    if (game.variant() == Variant::TriPeaks) {
        if (hit->pile.kind == PileKind::Tableau && hit->index >= 0 &&
            game.canMove(hit->pile, hit->index, {PileKind::Waste, 0}))
            doMove(hit->pile, hit->index, {PileKind::Waste, 0});
        return;
    }

    if (selection_) {
        const BoardHit sel = *selection_;
        const bool onSelection = hit->pile == sel.pile && hit->index >= sel.index;
        if (onSelection) {
            // Tapping the selected card again: up to a foundation if it can go there; otherwise
            // nothing happens and the card stays picked up.
            for (int f = 0; f < game.foundationCount(); ++f) {
                PileRef to{PileKind::Foundation, f};
                if (game.canMove(sel.pile, sel.index, to)) {
                    doMove(sel.pile, sel.index, to);
                    return;
                }
            }
            return;
        }
        if (game.canMove(sel.pile, sel.index, hit->pile)) {
            doMove(sel.pile, sel.index, hit->pile);
            return;
        }
        if (hit->index >= 0 && game.canPick(hit->pile, hit->index)) select(hit);
        else select(std::nullopt);
        return;
    }

    if (hit->index < 0 || !game.canPick(hit->pile, hit->index)) return;
    if (app_.settings().oneTapMoves) {
        if (auto to = game.bestDestination(hit->pile, hit->index)) {
            doMove(hit->pile, hit->index, *to);
            return;
        }
    }
    select(hit);
}

}  // namespace solitaire::ui
