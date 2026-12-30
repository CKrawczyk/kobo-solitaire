#include "app_shell.h"

#include <chrono>
#include <cstdio>

#include "persist/store.h"
#include "ui/screens/board_screen.h"

namespace solitaire {

AppShell::AppShell(Renderer& r, ui::Theme theme, persist::Paths paths, DisplayInfo hardware)
    : renderer_(r), theme_(std::move(theme)), paths_(std::move(paths)), hardware_(hardware) {
    if (auto text = persist::loadFile(paths_.settings)) {
        try {
            settings_ = core::Settings::fromJson(*text);
        } catch (const std::exception& e) {
            std::fprintf(stderr, "settings.json rejected: %s\n", e.what());
            persist::removeFile(paths_.settings);
        }
    }
    applySettings();
    if (auto text = persist::loadFile(paths_.game)) {
        try {
            game_ = core::Game::fromJson(*text);
            game_.setAutoPlay(settings_.freeCellAutoPlay);
            game_.setMixedRuns(settings_.spiderMixedRuns);
    game_.setKingAceWrap(settings_.kingAceWrap(game_.variant()));
    game_.setBakersGame(settings_.bakersGame);
    game_.setWasp(settings_.scorpionWasp);
            haveGame_ = true;
        } catch (const std::exception& e) {
            std::fprintf(stderr, "game.json rejected: %s\n", e.what());
            persist::removeFile(paths_.game);
        }
    }
}

void AppShell::applySettings() {
    ui::applyColorMode(theme_, hardware_, settings_.colorMode);
    game_.setAutoPlay(settings_.freeCellAutoPlay);
    game_.setMixedRuns(settings_.spiderMixedRuns);
    game_.setKingAceWrap(settings_.kingAceWrap(game_.variant()));
    game_.setBakersGame(settings_.bakersGame);
    game_.setWasp(settings_.scorpionWasp);
    ui::applyScreenRefreshInterval(renderer_, settings_.screenRefreshInterval);
}

void AppShell::saveGame() {
    if (!persist::saveFileAtomic(paths_.game, game_.toJson()))
        std::fprintf(stderr, "could not save game\n");
}

void AppShell::startNewGame(core::Variant v) {
    newGame_ = true;
    auto seed = static_cast<uint32_t>(
        std::chrono::system_clock::now().time_since_epoch().count() ^
        std::chrono::steady_clock::now().time_since_epoch().count());
    switch (v) {
        case core::Variant::Klondike: game_ = core::Game::newKlondike(seed, settings_.klondikeDraw); break;
        case core::Variant::Spiderette: game_ = core::Game::newSpiderette(seed); break;
        case core::Variant::Spider: game_ = core::Game::newSpider(seed, settings_.spiderSuits); break;
        case core::Variant::FreeCell: game_ = core::Game::newFreeCell(seed); break;
        case core::Variant::Pyramid: game_ = core::Game::newPyramid(seed); break;
        case core::Variant::TriPeaks: game_ = core::Game::newTriPeaks(seed); break;
        case core::Variant::Golf: game_ = core::Game::newGolf(seed); break;
        case core::Variant::Yukon: game_ = core::Game::newYukon(seed); break;
        case core::Variant::Scorpion: game_ = core::Game::newScorpion(seed, settings_.scorpionDownColumns); break;
        case core::Variant::FortyThieves: game_ = core::Game::newFortyThieves(seed); break;
        case core::Variant::Demon: game_ = core::Game::newDemon(seed, settings_.klondikeDraw); break;
        case core::Variant::DoubleKlondike:
            game_ = core::Game::newDoubleKlondike(seed, settings_.klondikeDraw);
            break;
    }
    game_.setAutoPlay(settings_.freeCellAutoPlay);
    game_.setMixedRuns(settings_.spiderMixedRuns);
    game_.setKingAceWrap(settings_.kingAceWrap(game_.variant()));
    game_.setBakersGame(settings_.bakersGame);
    game_.setWasp(settings_.scorpionWasp);
    haveGame_ = true;
    saveGame();
}

void AppShell::saveSettings() {
    if (!persist::saveFileAtomic(paths_.settings, settings_.toJson()))
        std::fprintf(stderr, "could not save settings\n");
    applySettings();
}

void AppShell::push(std::unique_ptr<ui::Screen> s) {
    stack_.push_back(std::move(s));
    navDirty_ = true;
}

void AppShell::pop() {
    if (!stack_.empty()) {
        retired_.push_back(std::move(stack_.back()));
        stack_.pop_back();
    }
    navDirty_ = true;
}

void AppShell::showBoard() {
    for (auto& s : stack_) retired_.push_back(std::move(s));
    stack_.clear();
    push(std::make_unique<ui::BoardScreen>(*this));
}

void AppShell::showStartScreen() {
    if (!hasGame()) startNewGame(core::Variant::Klondike);
    showBoard();
}

}  // namespace solitaire
