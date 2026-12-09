#include "ui/screens/settings_screen.h"

#include "core/settings.h"
#include "ui/app.h"
#include "ui/screens/rules_screen.h"

namespace solitaire::ui {

void SettingsScreen::layout() {
    const Theme& t = app_.theme();
    DisplayInfo d = app_.renderer().info();
    const int full = d.width - 2 * t.pad;
    const int half = (full - t.pad) / 2;
    const int quarter = (full - 3 * t.pad) / 4;
    const int third = (full - 2 * t.pad) / 3;
    const int h = t.touchTargetPx;
    int y = t.pad * 2 + t.titlePx + t.gap * 3;

    auto section = [&](Rect& label) {
        label = {t.pad, y, full, t.textPx};
        y += t.textPx + t.gap;
    };
    auto pair = [&](Button& a, const char* la, Button& b, const char* lb) {
        a.rect = {t.pad, y, half, h};
        a.label = la;
        b.rect = {t.pad * 2 + half, y, half, h};
        b.label = lb;
        y += h + t.gap * 4;
    };

    // Only the current game's own settings are shown; the others are kept off screen.
    for (Button* b : {&draw1_, &draw3_, &suits1_, &suits2_, &suits4_, &autoOn_, &autoOff_, &runsMixed_, &runsSuit_})
        *b = Button{};
    drawLabel_ = suitsLabel_ = autoLabel_ = runsLabel_ = Rect{};
    if (core::isSpiderFamily(game_)) {
        section(runsLabel_);
        pair(runsMixed_, "Any suits", runsSuit_, "One suit only");
    }
    if (game_ == core::Variant::FreeCell) {
        section(autoLabel_);
        pair(autoOff_, "When I move them", autoOn_, "Automatically");
    }
    if (core::usesWaste(game_)) {
        section(drawLabel_);
        pair(draw1_, "Draw 1", draw3_, "Draw 3");
    }
    if (game_ == core::Variant::Spider) {
        section(suitsLabel_);
        Button* b[] = {&suits1_, &suits2_, &suits4_};
        const char* l[] = {"1 suit", "2 suits", "4 suits"};
        for (int i = 0; i < 3; ++i) {
            b[i]->rect = {t.pad + i * (third + t.pad), y, third, h};
            b[i]->label = l[i];
        }
        y += h + t.gap * 4;
    }
    section(colourLabel_);
    pair(colour_, "Colour", blackWhite_, "Black and white");
    section(tapLabel_);
    pair(selectPlace_, "Select, then place", oneTap_, "Move straight away");
    section(refreshLabel_);
    Button* refresh[] = {&refresh5_, &refresh10_, &refresh25_, &refreshNever_};
    const char* labels[] = {"5", "10", "25", "Never"};
    for (int i = 0; i < 4; ++i) {
        refresh[i]->rect = {t.pad + i * (quarter + t.pad), y, quarter, h};
        refresh[i]->label = labels[i];
    }
    back_.rect = {t.pad, d.height - t.pad - h, full, h};
    back_.label = "Back";
    rules_.rect = {t.pad, back_.rect.y - t.gap * 3 - h, full, h};
    rules_.label = "Rules of " + RulesScreen::title(game_);
}

void SettingsScreen::draw() {
    layout();
    Renderer& r = app_.renderer();
    const Theme& t = app_.theme();
    DisplayInfo d = r.info();
    const core::Settings& s = app_.settings();
    r.fillRect({0, 0, d.width, d.height}, Gray::White);

    Label title;
    title.rect = {t.pad, t.pad * 2, d.width - 2 * t.pad, t.titlePx};
    title.text = "Settings";
    title.bold = true;
    title.sizePx = t.titlePx;
    title.draw(r, t);

    auto heading = [&](Rect rect, const char* text) {
        Label l;
        l.rect = rect;
        l.text = text;
        l.align = TextStyle::Align::Left;
        l.bold = true;
        l.draw(r, t);
    };
    if (core::usesWaste(game_)) {
        heading(drawLabel_, "Draw (for new Klondike and Demon games)");
        draw1_.toggled = s.klondikeDraw == 1;
        draw3_.toggled = s.klondikeDraw == 3;
        draw1_.draw(r, t);
        draw3_.draw(r, t);
    }
    if (core::isSpiderFamily(game_)) {
        heading(runsLabel_, "Runs that move together");
        runsMixed_.toggled = s.spiderMixedRuns;
        runsSuit_.toggled = !s.spiderMixedRuns;
        runsMixed_.draw(r, t);
        runsSuit_.draw(r, t);
    }
    if (game_ == core::Variant::FreeCell) {
        heading(autoLabel_, "Cards to the foundations");
        autoOff_.toggled = !s.freeCellAutoPlay;
        autoOn_.toggled = s.freeCellAutoPlay;
        autoOff_.draw(r, t);
        autoOn_.draw(r, t);
    }
    if (game_ == core::Variant::Spider) {
        heading(suitsLabel_, "Spider suits (for new games)");
        suits1_.toggled = s.spiderSuits == 1;
        suits2_.toggled = s.spiderSuits == 2;
        suits4_.toggled = s.spiderSuits == 4;
        suits1_.draw(r, t);
        suits2_.draw(r, t);
        suits4_.draw(r, t);
    }

    heading(colourLabel_, "Red suits");
    colour_.toggled = s.colorMode == core::ColorMode::Color;
    blackWhite_.toggled = s.colorMode == core::ColorMode::BlackAndWhite;
    colour_.draw(r, t);
    blackWhite_.draw(r, t);

    heading(tapLabel_, "Tapping a card");
    selectPlace_.toggled = !s.oneTapMoves;
    oneTap_.toggled = s.oneTapMoves;
    selectPlace_.draw(r, t);
    oneTap_.draw(r, t);

    heading(refreshLabel_, "Full screen refresh every");
    refresh5_.toggled = s.screenRefreshInterval == core::ScreenRefreshInterval::Every5;
    refresh10_.toggled = s.screenRefreshInterval == core::ScreenRefreshInterval::Every10;
    refresh25_.toggled = s.screenRefreshInterval == core::ScreenRefreshInterval::Every25;
    refreshNever_.toggled = s.screenRefreshInterval == core::ScreenRefreshInterval::Never;
    refresh5_.draw(r, t);
    refresh10_.draw(r, t);
    refresh25_.draw(r, t);
    refreshNever_.draw(r, t);

    rules_.draw(r, t);
    back_.draw(r, t);
}

void SettingsScreen::onTap(Tap tap) {
    core::Settings& s = app_.settings();
    bool changed = true;
    if (draw1_.hit(tap)) s.klondikeDraw = 1;
    else if (draw3_.hit(tap)) s.klondikeDraw = 3;
    else if (runsMixed_.hit(tap)) s.spiderMixedRuns = true;
    else if (runsSuit_.hit(tap)) s.spiderMixedRuns = false;
    else if (autoOff_.hit(tap)) s.freeCellAutoPlay = false;
    else if (autoOn_.hit(tap)) s.freeCellAutoPlay = true;
    else if (suits1_.hit(tap)) s.spiderSuits = 1;
    else if (suits2_.hit(tap)) s.spiderSuits = 2;
    else if (suits4_.hit(tap)) s.spiderSuits = 4;
    else if (colour_.hit(tap)) s.colorMode = core::ColorMode::Color;
    else if (blackWhite_.hit(tap)) s.colorMode = core::ColorMode::BlackAndWhite;
    else if (selectPlace_.hit(tap)) s.oneTapMoves = false;
    else if (oneTap_.hit(tap)) s.oneTapMoves = true;
    else if (refresh5_.hit(tap)) s.screenRefreshInterval = core::ScreenRefreshInterval::Every5;
    else if (refresh10_.hit(tap)) s.screenRefreshInterval = core::ScreenRefreshInterval::Every10;
    else if (refresh25_.hit(tap)) s.screenRefreshInterval = core::ScreenRefreshInterval::Every25;
    else if (refreshNever_.hit(tap)) s.screenRefreshInterval = core::ScreenRefreshInterval::Never;
    else changed = false;

    if (changed) {
        app_.saveSettings();
        draw();
        app_.renderer().flushFull();
        return;
    }
    if (rules_.hit(tap)) app_.push(std::make_unique<RulesScreen>(app_, game_));
    else if (back_.hit(tap)) app_.pop();
}

}  // namespace solitaire::ui
