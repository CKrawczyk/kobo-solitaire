#pragma once
#include <vector>

#include "core/game.h"
#include "ui/page.h"

namespace solitaire::ui {

// The list of games, opened by New: one row per game with a line about it. Tapping one starts it
// (the game being played is lost); Cancel goes back to it.
class NewGameScreen : public Page {
public:
    explicit NewGameScreen(App& app);
    void draw() override;
    void onTap(Tap tap) override;

    static const std::vector<core::Variant>& games();

private:
    void layout();

    std::vector<ListRow> rows_;
    TextButton cancel_{};
    bool inProgress_ = false;
};

}  // namespace solitaire::ui
