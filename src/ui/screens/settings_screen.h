#pragma once
#include "core/game.h"
#include "ui/screens/screen.h"
#include "ui/widgets.h"

namespace solitaire::ui {

// Settings for the game being played: the shared ones (red suits, tapping, refreshes) plus the
// draw mode for Klondike or the number of suits for Spider (both apply to new games).
class SettingsScreen : public Screen {
public:
    SettingsScreen(App& app, core::Variant game) : Screen(app), game_(game) {}
    void draw() override;
    void onTap(Tap tap) override;

private:
    void layout();

    Rect drawLabel_{}, suitsLabel_{}, autoLabel_{}, runsLabel_{}, colourLabel_{}, tapLabel_{}, refreshLabel_{};
    Button draw1_{}, draw3_{};
    Button suits1_{}, suits2_{}, suits4_{};
    Button autoOn_{}, autoOff_{};
    Button runsMixed_{}, runsSuit_{};
    Button colour_{}, blackWhite_{};
    Button selectPlace_{}, oneTap_{};
    Button refresh5_{}, refresh10_{}, refresh25_{}, refreshNever_{};
    Button rules_{}, back_{};
    core::Variant game_;
};

}  // namespace solitaire::ui
