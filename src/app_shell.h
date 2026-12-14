#pragma once
// The App implementation shared by the device/simulator binary and the screenshot tool.
#include <memory>
#include <vector>

#include "core/game.h"
#include "core/settings.h"
#include "persist/paths.h"
#include "ui/app.h"

namespace solitaire {

class AppShell : public ui::App {
public:
    AppShell(Renderer& r, ui::Theme theme, persist::Paths paths, DisplayInfo hardware);

    Renderer& renderer() override { return renderer_; }
    const ui::Theme& theme() const override { return theme_; }

    core::Game& game() override { return game_; }
    bool hasGame() const override { return haveGame_ && !game_.isWon(); }
    void saveGame() override;
    void startNewGame(core::Variant v) override;

    core::Settings& settings() override { return settings_; }
    void saveSettings() override;

    void push(std::unique_ptr<ui::Screen> s) override;
    void pop() override;
    void showBoard() override;
    void requestExit() override { exitRequested_ = true; }
    BatteryStatus battery() override { return readBattery(); }

    // Shell-only.
    void showStartScreen();  // the saved game, or a new Klondike game if there is none
    ui::Screen* top() { return stack_.empty() ? nullptr : stack_.back().get(); }
    bool exitRequested() const { return exitRequested_; }
    bool consumeNavDirty() { bool v = navDirty_; navDirty_ = false; return v; }
    // A new game has been started since the last call (its first picture gets a clean refresh).
    bool consumeNewGame() { bool v = newGame_; newGame_ = false; return v; }
    // Screens replaced during a tap are kept alive until the tap has finished.
    void releaseRetired() { retired_.clear(); }

private:
    void applySettings();

    Renderer& renderer_;
    ui::Theme theme_;
    persist::Paths paths_;
    DisplayInfo hardware_;
    core::Game game_;
    bool haveGame_ = false;
    core::Settings settings_;
    std::vector<std::unique_ptr<ui::Screen>> stack_, retired_;
    bool navDirty_ = false, exitRequested_ = false, newGame_ = false;
};

}  // namespace solitaire
