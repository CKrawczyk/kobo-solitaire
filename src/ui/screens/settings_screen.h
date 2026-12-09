#pragma once
#include <vector>

#include "core/game.h"
#include "ui/page.h"

namespace solitaire::ui {

// Settings for the game being played: the shared ones (red suits, tapping, refreshes) plus the
// draw mode for Klondike or the number of suits for Spider (both apply to new games).
class SettingsScreen : public Page {
public:
    SettingsScreen(App& app, core::Variant game) : Page(app), game_(game) {}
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
    ListRow rules_{};
    TextButton back_{};
    core::Variant game_;
};

}  // namespace solitaire::ui
