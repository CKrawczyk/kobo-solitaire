#pragma once
#include <string>
#include <vector>

#include "core/game.h"
#include "ui/screens/screen.h"
#include "ui/widgets.h"

namespace solitaire::ui {

// The basic rules of one game, in plain words (opened from Settings), with a Back button.
class RulesScreen : public Screen {
public:
    RulesScreen(App& app, core::Variant game) : Screen(app), game_(game) {}
    void draw() override;
    void onTap(Tap tap) override;

    // Title and paragraphs for a game (shared with the tests).
    static std::string title(core::Variant v);
    static std::vector<std::string> paragraphs(core::Variant v);

private:
    core::Variant game_;
    Button back_{};
};

}  // namespace solitaire::ui
