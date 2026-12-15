#pragma once
#include <vector>

#include "core/game.h"
#include "ui/page.h"

namespace solitaire::ui {

// Settings for the game being played: its own (draw mode, suits, ...) and the shared red suits and
// tapping, with rows for "Screen and power" and the rules. With `screenAndPower`, the page that
// row opens instead: full refreshes, following the tilt sensor, exiting when idle (every game).
class SettingsScreen : public Page {
public:
    SettingsScreen(App& app, core::Variant game, bool screenAndPower = false)
        : Page(app), game_(game), power_(screenAndPower) {}
    void draw() override;
    void onTap(Tap tap) override;

private:
    // One setting: a heading over its choices; `apply` sets the chosen one.
    struct Section {
        std::string heading;
        Rect headingRect;
        std::vector<Choice> choices;
        int chosen = -1;
        void (*apply)(core::Settings&, int) = nullptr;
    };
    void layout();

    std::vector<Section> sections_;
    ListRow rules_{}, powerRow_{};
    TextButton back_{};
    core::Variant game_;
    bool power_ = false;
};

}  // namespace solitaire::ui
