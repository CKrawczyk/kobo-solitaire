#include "ui/screens/settings_screen.h"

#include <algorithm>

#include "core/settings.h"
#include "ui/app.h"
#include "ui/screens/rules_screen.h"

namespace solitaire::ui {

using core::ScreenRefreshInterval;
using core::Variant;

void SettingsScreen::layout() {
    const Theme& t = app_.theme();
    const DisplayInfo d = app_.renderer().info();
    const core::Settings& s = app_.settings();
    sections_.clear();
    auto add = [&](std::string heading, std::vector<std::string> labels, int chosen,
                   void (*apply)(core::Settings&, int)) {
        Section sec;
        sec.heading = std::move(heading);
        for (auto& l : labels) sec.choices.push_back({{}, std::move(l)});
        sec.chosen = chosen;
        sec.apply = apply;
        sections_.push_back(std::move(sec));
    };

    if (!power_) {
        // Only the current game's own settings, then the shared ones.
        if (core::isSpiderFamily(game_))
            add("Runs that move together", {"Any suits", "One suit only"}, s.spiderMixedRuns ? 0 : 1,
                [](core::Settings& c, int i) { c.spiderMixedRuns = i == 0; });
        if (game_ == Variant::Golf)
            add("King and Ace", {"Next to each other", "Not next to each other"}, s.golfWrap ? 0 : 1,
                [](core::Settings& c, int i) { c.golfWrap = i == 0; });
        if (game_ == Variant::TriPeaks)
            add("King and Ace", {"Next to each other", "Not next to each other"}, s.triPeaksWrap ? 0 : 1,
                [](core::Settings& c, int i) { c.triPeaksWrap = i == 0; });
        if (game_ == Variant::Scorpion) {
            add("Face-down cards (for new games)", {"First four columns", "First three (Scorpion II)"},
                s.scorpionDownColumns == 3 ? 1 : 0,
                [](core::Settings& c, int i) { c.scorpionDownColumns = i == 1 ? 3 : 4; });
            add("On an empty column", {"Kings only", "Any card (Wasp)"}, s.scorpionWasp ? 1 : 0,
                [](core::Settings& c, int i) { c.scorpionWasp = i == 1; });
        }
        if (game_ == Variant::FreeCell)
            add("Build down", {"Alternating colours", "By suit (Baker's Game)"}, s.bakersGame ? 1 : 0,
                [](core::Settings& c, int i) { c.bakersGame = i == 1; });
        if (game_ == Variant::FreeCell)
            add("Cards to the foundations", {"When I move them", "Automatically"}, s.freeCellAutoPlay ? 1 : 0,
                [](core::Settings& c, int i) { c.freeCellAutoPlay = i == 1; });
        if (core::usesWaste(game_))
            add("Draw (for new Klondike and Demon games)", {"Draw 1", "Draw 3"}, s.klondikeDraw == 1 ? 0 : 1,
                [](core::Settings& c, int i) { c.klondikeDraw = i == 0 ? 1 : 3; });
        if (game_ == Variant::Spider)
            add("Spider suits (for new games)", {"1 suit", "2 suits", "4 suits"},
                s.spiderSuits == 1 ? 0 : s.spiderSuits == 2 ? 1 : 2,
                [](core::Settings& c, int i) { c.spiderSuits = i == 0 ? 1 : i == 1 ? 2 : 4; });
        add("Red suits", {"Colour", "Black and white"}, s.colorMode == core::ColorMode::Color ? 0 : 1,
            [](core::Settings& c, int i) {
                c.colorMode = i == 0 ? core::ColorMode::Color : core::ColorMode::BlackAndWhite;
            });
        // (TriPeaks and Golf: a tap always plays the card, so there's nothing to choose.)
        if (!core::playsToWaste(game_))
            add("Tapping a card", {"Select, then place", "Move straight away"}, s.oneTapMoves ? 1 : 0,
                [](core::Settings& c, int i) { c.oneTapMoves = i == 1; });
    } else {
        const auto every = s.screenRefreshInterval;
        add("Full screen refresh after", {"5 taps", "10 taps", "25 taps", "Never"},
            every == ScreenRefreshInterval::Every5    ? 0
            : every == ScreenRefreshInterval::Every10 ? 1
            : every == ScreenRefreshInterval::Every25 ? 2
                                                      : 3,
            [](core::Settings& c, int i) {
                static const ScreenRefreshInterval v[] = {ScreenRefreshInterval::Every5, ScreenRefreshInterval::Every10,
                                                          ScreenRefreshInterval::Every25, ScreenRefreshInterval::Never};
                c.screenRefreshInterval = v[i];
            });
        using Turn = core::Settings::TurnScreen;
        add("Turn the screen", {"Tilting", "Button", "Never"},
            s.turnScreen == Turn::WithReader ? 0 : s.turnScreen == Turn::Button ? 1 : 2,
            [](core::Settings& c, int i) {
                static const Turn v[] = {Turn::WithReader, Turn::Button, Turn::Never};
                c.turnScreen = v[i];
            });
        add("Exit when left alone for", {"2 min", "5 min", "10 min", "Never"},
            s.idleExitMinutes == 2 ? 0 : s.idleExitMinutes == 5 ? 1 : s.idleExitMinutes == 10 ? 2 : 3,
            [](core::Settings& c, int i) {
                static const int v[] = {2, 5, 10, 0};
                c.idleExitMinutes = v[i];
            });
    }

    // Back along the bottom, the rules and "Screen and power" just above it (game page only);
    // the sections share the space above those.
    const int m = margin();
    const int footerH = t.touchTargetPx + t.mm(3);
    back_.rect = {0, d.height - footerH, d.width, t.touchTargetPx};
    back_.label = "Back";
    const int rowH = t.mm(13);
    rules_.rect = {m, back_.rect.y - t.mm(2) - rowH, d.width - 2 * m, rowH};
    rules_.title = "Rules of " + RulesScreen::title(game_);
    rules_.detail = "How to play";
    powerRow_.rect = {m, rules_.rect.y - rowH, d.width - 2 * m, rowH};
    powerRow_.title = "Screen and power";
    powerRow_.detail = "Refreshes, turning the screen, exiting when idle";
    if (power_) rules_.rect = powerRow_.rect = {m, back_.rect.y - t.mm(2), d.width - 2 * m, 0};

    const int headingH = t.textPx * 14 / 10;
    const int natural = headingH + t.touchTargetPx + t.mm(3);  // heading, choices, space and a rule
    const int top = headerHeight(true);
    const int room = powerRow_.rect.y - t.mm(2) - top;
    const int n = static_cast<int>(sections_.size());
    const int step = std::min(natural, room / std::max(1, n));
    int y = top;
    for (Section& sec : sections_) {
        sec.headingRect = {m, y, d.width - 2 * m, headingH};
        const int k = static_cast<int>(sec.choices.size());
        const int w = (d.width - 2 * m) / k;
        for (int i = 0; i < k; ++i) {
            sec.choices[i].rect = {m + i * w, y + headingH, w, std::min(t.touchTargetPx, step - headingH)};
            sec.choices[i].chosen = i == sec.chosen;
        }
        y += step;
    }
}

void SettingsScreen::draw() {
    layout();
    Renderer& r = app_.renderer();
    const Theme& t = app_.theme();
    if (power_) drawHeader("Screen and power", "For every game");
    else drawHeader("Settings", RulesScreen::title(game_));
    TextStyle st;
    st.bold = true;
    st.sizePx = t.textPx;
    st.align = TextStyle::Align::Left;
    for (size_t i = 0; i < sections_.size(); ++i) {
        const Section& sec = sections_[i];
        // A rule over each section.
        r.fillRect({sec.headingRect.x, sec.headingRect.y - t.thinLine, sec.headingRect.w, t.thinLine}, Gray::Black);
        r.drawText(sec.headingRect, sec.heading, st);
        for (const Choice& c : sec.choices) c.draw(r, t);
    }
    if (!power_) {
        r.fillRect({powerRow_.rect.x, powerRow_.rect.y - t.thinLine, powerRow_.rect.w, t.thinLine}, Gray::Black);
        powerRow_.draw(r, t);
        rules_.draw(r, t);
    }
    back_.draw(r, t);
}

void SettingsScreen::onTap(Tap tap) {
    for (Section& sec : sections_)
        for (int i = 0; i < static_cast<int>(sec.choices.size()); ++i)
            if (sec.choices[i].hit(tap)) {
                if (i == sec.chosen) return;
                sec.apply(app_.settings(), i);
                app_.saveSettings();
                draw();
                app_.renderer().flushFull();
                return;
            }
    if (!power_ && rules_.hit(tap)) app_.push(std::make_unique<RulesScreen>(app_, game_));
    else if (!power_ && powerRow_.hit(tap)) app_.push(std::make_unique<SettingsScreen>(app_, game_, true));
    else if (back_.hit(tap)) app_.pop();
}

}  // namespace solitaire::ui
