#include "ui/screens/board_screen.h"

#include <algorithm>
#include <ctime>
#include <string>
#include <vector>

#include "ui/app.h"
#include "ui/page.h"
#include "ui/screens/new_game_screen.h"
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
    return {0, 0, g.width, statusLineHeight(app_.theme())};
}

namespace {
std::string plural(int n, const char* one, const char* many) {
    return std::to_string(n) + " " + (n == 1 ? one : many);
}
}  // namespace

std::vector<std::string> BoardScreen::gameTexts() const {
    // The game, its mode and progress, longest first: the first that fits is shown.
    const core::Game& game = app_.game();
    const Variant v = game.variant();
    std::string name = v == Variant::Klondike         ? "Klondike"
                       : v == Variant::DoubleKlondike ? "Double Klondike"
                       : v == Variant::Spiderette     ? "Spiderette"
                       : v == Variant::Spider         ? "Spider"
                       : v == Variant::FreeCell       ? "FreeCell"
                       : v == Variant::Demon          ? "Demon"
                       : v == Variant::Pyramid        ? "Pyramid"
                                                      : "TriPeaks";
    std::string mode;
    if (v == Variant::Spider) mode = plural(game.suits(), "suit", "suits");
    else if (core::isKlondikeFamily(v) || v == Variant::Demon) mode = game.drawCount() == 3 ? "Draw 3" : "Draw 1";
    std::string progress = v == Variant::Pyramid
                               ? "Pass " + std::to_string(game.layout().passes) + " of " + std::to_string(core::kPyramidPasses)
                               : plural(game.moves(), "move", "moves");
    const std::string dot = " · ";
    std::vector<std::string> out;
    if (!mode.empty()) out.push_back(name + dot + mode + dot + progress);
    out.push_back(name + dot + progress);
    out.push_back(progress);
    return out;
}

std::string BoardScreen::statusText() { return statusKey(app_.battery(), gameTexts()); }

void BoardScreen::drawStatus(Renderer& r, const Theme& t) {
    shownStatus_ = statusText();
    drawStatusLine(r, t, view_.geometry().width, app_.battery(), gameTexts());
}

void BoardScreen::onTick(uint32_t) {
    if (statusText() == shownStatus_) return;
    draw();
    app_.renderer().flushPartial(statusArea());
}

Rect BoardScreen::barArea() const {
    const BoardGeometry& g = view_.geometry();
    return {0, g.barY - app_.theme().thinLine, g.width, g.barH + app_.theme().thinLine};
}

void BoardScreen::layoutBar() {
    const BoardGeometry& g = view_.geometry();
    const core::Game& game = app_.game();
    extra_.enabled = true;
    if (game.canAutoFinish()) {
        extra_.label = "Finish";
        extraIcon_ = Icon::Finish;
    } else if (game.canSwitchToDrawOne()) {
        extra_.label = "Draw 1";
        extraIcon_ = Icon::DrawOne;
    } else {
        extra_.label = "";
        extra_.enabled = false;
    }
    // Exit, New, Undo, [Draw 1 / Finish], Settings: equal parts of the width.
    const int n = extra_.enabled ? 5 : 4;
    exit_ = {g.barSlot(0, n), "Exit"};
    new_ = {g.barSlot(1, n), "New"};
    undo_ = {g.barSlot(2, n), "Undo"};
    undo_.enabled = game.canUndo();
    if (extra_.enabled) extra_.rect = g.barSlot(3, n);
    else extra_.rect = {};
    settings_ = {g.barSlot(n - 1, n), "Settings"};
}

void BoardScreen::drawBar(Renderer& r, const Theme& t) {
    layoutBar();
    const BoardGeometry& g = view_.geometry();
    r.fillRect({0, g.barY - t.thinLine, g.width, t.thinLine}, Gray::Black);  // a rule above the bar
    auto tool = [&](const Button& b, Icon icon) {
        // An icon over its label, no box: the whole slot is the button.
        const Gray shade = b.enabled ? Gray::Black : Gray::Mid;
        const int iconPx = b.rect.h * 40 / 100, labelPx = t.smallPx;
        const int top = b.rect.y + (b.rect.h - iconPx - labelPx - t.gap) / 2;
        drawIcon(r, icon, {b.rect.x, top, b.rect.w, iconPx}, static_cast<float>(t.mm(0.45)), shade);
        TextStyle st;
        st.sizePx = labelPx;
        st.shade = shade;
        r.drawText({b.rect.x, top + iconPx + t.gap / 2, b.rect.w, labelPx + t.gap}, b.label, st);
    };
    tool(exit_, Icon::Exit);
    tool(new_, Icon::New);
    tool(undo_, Icon::Undo);
    if (extra_.enabled) tool(extra_, extraIcon_);
    tool(settings_, Icon::Settings);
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
        case Ask::PickGame:  // a page of its own
            dialog_.reset();
            ask_ = Ask::None;
            selection_.reset();
            app_.push(std::make_unique<NewGameScreen>(app_));
            return;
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
    dirty = inflate(dirty, pad).unite(barArea()).unite(statusArea());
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
            case Ask::PickGame: break;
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
