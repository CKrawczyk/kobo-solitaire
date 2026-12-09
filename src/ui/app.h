#pragma once
#include <memory>

#include "platform/battery.h"
#include "core/game.h"
#include "core/settings.h"
#include "platform/renderer.h"
#include "ui/screens/screen.h"
#include "ui/theme.h"

namespace solitaire::ui {

// What the screens talk to. Implemented by the app shell in main.cpp (and the screenshot tool),
// which owns the backends, saving and the screen stack.
class App {
public:
    virtual ~App() = default;

    virtual Renderer& renderer() = 0;
    virtual const Theme& theme() const = 0;

    // The current game (saved after every change). hasGame(): one is in progress and not won.
    virtual core::Game& game() = 0;
    virtual bool hasGame() const = 0;
    virtual void saveGame() = 0;
    virtual void startNewGame(core::Variant v) = 0;  // Klondike uses settings().klondikeDraw

    virtual core::Settings& settings() = 0;
    virtual void saveSettings() = 0;  // also re-applies colour mode and refresh cadence

    // Navigation. Transitions trigger a full redraw + full refresh.
    virtual void push(std::unique_ptr<Screen> s) = 0;
    virtual void pop() = 0;
    virtual void showBoard() = 0;  // replaces the whole stack with the game board
    virtual void requestExit() = 0;

    // Battery level for the status line: percent -1 if there's no battery to show.
    virtual BatteryStatus battery() = 0;
};

}  // namespace solitaire::ui
