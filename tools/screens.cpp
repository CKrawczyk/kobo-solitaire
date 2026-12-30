// Host tool: runs the real screens on an in-memory display.
//   solitaire_screens shots <out-dir> <assets-dir>   saves PPM screenshots of key screens
//   solitaire_screens fuzz <taps> <assets-dir>        random taps everywhere (crash hunting)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <random>
#include <string>

#include "app_shell.h"
#include "platform/canvas_renderer.h"
#include "ui/board_view.h"
#include "ui/screens/rules_screen.h"
#include "ui/screens/settings_screen.h"

using namespace solitaire;
namespace fs = std::filesystem;

class HeadlessRenderer : public CanvasRenderer {
public:
    bool init(int w, int h, int dpi, bool color, const std::string& assets) {
        info_ = {w, h, dpi, color};
        return canvas_.init(w, h, assets + "/DejaVuSans.ttf", assets + "/DejaVuSans-Bold.ttf");
    }
    DisplayInfo info() const override { return info_; }
    // The play-tests check the rules and where taps land, not pixels (the screenshots do that):
    // with skipPixels, drawing is skipped, which makes them several times faster.
    bool skipPixels = false;
    void fillRect(Rect r, Gray shade, Color accent = Color::None) override {
        if (!skipPixels) CanvasRenderer::fillRect(r, shade, accent);
    }
    void fillRoundRect(Rect r, int radius, Gray shade, Color accent = Color::None) override {
        if (!skipPixels) CanvasRenderer::fillRoundRect(r, radius, shade, accent);
    }
    void drawText(Rect r, std::string_view text, const TextStyle& style) override {
        if (!skipPixels) CanvasRenderer::drawText(r, text, style);
    }
    void drawLine(Point a, Point b, int thicknessPx, Gray shade) override {
        if (!skipPixels) CanvasRenderer::drawLine(a, b, thicknessPx, shade);
    }
    void strokePolyline(const float* xy, int points, float widthPx, Gray shade) override {
        if (!skipPixels) CanvasRenderer::strokePolyline(xy, points, widthPx, shade);
    }
    void flushPartial(Rect r) override { ++partials; last = r; }
    void flushFull() override { ++fulls; last = {0, 0, info_.width, info_.height}; }
    void save(const std::string& path) const {
        FILE* f = std::fopen(path.c_str(), "wb");
        std::fprintf(f, "P6\n%d %d\n255\n", canvas_.width(), canvas_.height());
        const uint8_t* p = canvas_.pixels();
        for (int i = 0; i < canvas_.width() * canvas_.height(); ++i) std::fwrite(p + i * 4, 1, 3, f);
        std::fclose(f);
    }
    int partials = 0, fulls = 0;
    Rect last{};

private:
    DisplayInfo info_{};
};

namespace {
Tap centre(Rect r) { return {r.x + r.w / 2, r.y + r.h / 2, false}; }
// Buttons in the game's bar: Exit, New, Undo, Settings, and Draw 1 / Finish when they apply.
int barButtons(const core::Game& g) { return g.canAutoFinish() || g.canSwitchToDrawOne() ? 5 : 4; }
Tap upper(Rect r, int dy) { return {r.x + r.w / 2, r.y + dy, false}; }

struct Rig {
    HeadlessRenderer renderer;
    ui::Theme theme;
    std::unique_ptr<AppShell> app;
    ui::BoardView view{ui::BoardGeometry{}};  // follows the current game's column count

    Rig(const std::string& assets, const std::string& data, int w = 1264, int h = 1680) {
        if (!renderer.init(w, h, 300, true, assets)) { std::fprintf(stderr, "init failed\n"); std::exit(1); }
        theme = ui::makeTheme(renderer.info(), assets);
        fs::remove_all(data);
        app = std::make_unique<AppShell>(renderer, theme, persist::resolveDataDir(data.c_str()), renderer.info());
        app->showStartScreen();
        settle();
    }
    void settle() {
        view = ui::BoardView(ui::computeGeometry(renderer.info(), app->theme(), ui::BoardView::gridColumns(app->game())));
        if (app->consumeNavDirty() && app->top()) { app->top()->draw(); renderer.flushFull(); }
    }
    void tap(Tap t) {
        app->top()->onTap(t);
        app->releaseRetired();
        settle();
    }
    void shot(const std::string& dir, const std::string& name) {
        renderer.save(dir + "/" + name + ".ppm");
        std::printf("  %s\n", name.c_str());
    }
};
}  // namespace

// Spider: a new deal, and a late position with long columns (as a real game reaches).
void spiderShots(Rig& rig, const std::string& out, const std::string& suffix) {
    auto& app = *rig.app;
    app.game() = core::Game::newSpider(1234, 4);
    app.showBoard();
    rig.settle();
    rig.shot(out, "15-spider-start" + suffix);

    core::Layout l;
    const core::Suit suits[4] = {core::Suit::Spades, core::Suit::Hearts, core::Suit::Diamonds, core::Suit::Clubs};
    std::vector<core::Card> pool = core::shuffledSpiderDecks(99, 4);
    // Two runs completed; a long mixed run in column 0, others of varying length.
    size_t next = 0;
    auto take = [&](bool up) { core::Card c = pool[next++]; c.faceUp = up; return c; };
    l.foundations[0] = {}; l.foundations[1] = {};
    for (int f = 0; f < 2; ++f)
        for (int r = 13; r >= 1; --r) l.foundations[static_cast<size_t>(f)].push_back({static_cast<uint8_t>(r), suits[f], true});
    // Remove those 26 cards' worth from the pool by skipping 26 (card identity doesn't matter here).
    next = 26;
    for (int i = 0; i < 4; ++i) l.tableau[0].push_back(take(false));
    for (int r = 13; r >= 2; --r) l.tableau[0].push_back({static_cast<uint8_t>(r), suits[r % 4], true});
    next += 12;
    const int up[10] = {0, 5, 3, 7, 2, 4, 1, 6, 3, 2};
    const int down[10] = {0, 3, 3, 2, 4, 1, 3, 2, 2, 0};
    for (int c = 1; c < 10; ++c) {
        for (int i = 0; i < down[c]; ++i) l.tableau[static_cast<size_t>(c)].push_back(take(false));
        for (int i = 0; i < up[c]; ++i) l.tableau[static_cast<size_t>(c)].push_back(take(true));
    }
    while (next < pool.size()) l.stock.push_back(take(false));
    app.game() = core::Game::withLayout(core::Variant::Spider, l, 1);
    app.showBoard();
    rig.settle();
    rig.shot(out, "16-spider-late" + suffix);
}

int landscape(const std::string& out, const std::string& assets) {
    fs::create_directories(out);
    Rig rig(assets, "/tmp/solitaire-land-data", 1680, 1264);
    spiderShots(rig, out, "-landscape");

    // TriPeaks is played in landscape on the device: a deal, some play by tapping, the game list.
    auto& app = *rig.app;
    app.game() = core::Game::newTriPeaks(12);
    app.showBoard();
    rig.settle();
    rig.shot(out, "30-tripeaks-landscape");
    for (int round = 0; round < 6; ++round) {
        bool moved = true;
        while (moved) {
            moved = false;
            for (int i = 27; i >= 0 && !moved; --i)
                if (app.game().canMove({core::PileKind::Tableau, i}, 0, {core::PileKind::Waste, 0})) {
                    const int before = app.game().moves();
                    rig.tap(upper(rig.view.cardRect(app.game(), {core::PileKind::Tableau, i}, 0), 20));
                    if (app.game().moves() == before) {
                        std::fprintf(stderr, "landscape tripeaks: tap on place %d did nothing\n", i);
                        return 1;
                    }
                    moved = true;
                }
        }
        rig.tap(centre(rig.view.stockRect(app.game())));
    }
    rig.shot(out, "31-tripeaks-landscape-play");
    const auto& g = rig.view.geometry();
    rig.tap(centre(g.barSlot(1, barButtons(app.game()))));  // New
    rig.shot(out, "32-landscape-game-list");
    app.showBoard();
    rig.settle();
    rig.tap(centre(g.barSlot(barButtons(app.game()) - 1, barButtons(app.game()))));  // Settings
    rig.shot(out, "33-landscape-settings");
    app.push(std::make_unique<ui::RulesScreen>(app, core::Variant::TriPeaks));
    rig.settle();
    rig.shot(out, "34-landscape-rules");
    return 0;
}

int shots(const std::string& out, const std::string& assets) {
    fs::create_directories(out);
    Rig rig(assets, "/tmp/solitaire-shots-data");
    auto& app = *rig.app;
    rig.shot(out, "01-first-run");

    app.startNewGame(core::Variant::Klondike);
    app.showBoard();
    rig.settle();
    rig.shot(out, "02-klondike-start");

    // Deal twice from the stock (Draw 3 fan).
    const auto& g = rig.view.geometry();
    rig.tap(centre(rig.view.stockRect(app.game())));
    rig.tap(centre(rig.view.stockRect(app.game())));
    rig.shot(out, "03-klondike-dealt");

    // Select the first pickable face-up tableau card that has somewhere to go.
    for (int c = 0; c < app.game().columns(); ++c) {
        core::PileRef p{core::PileKind::Tableau, c};
        const auto& cards = app.game().pile(p);
        if (cards.empty()) continue;
        int top = static_cast<int>(cards.size()) - 1;
        if (app.game().bestDestination(p, top)) {
            rig.tap(upper(rig.view.cardRect(app.game(), p, top), 20));
            break;
        }
    }
    rig.shot(out, "04-klondike-selected");

    // Draw 1 confirmation.
    rig.tap(centre(g.barSlot(3, 5)));  // Draw 1
    rig.shot(out, "05-draw1-confirm");
    rig.tap({rig.renderer.info().width / 2 + 150, 0, false});  // miss (modal): stays
    // Accept: the dialog's second button sits right of centre near its bottom.
    for (int y = rig.renderer.info().height / 2; y < rig.renderer.info().height * 3 / 4; y += 10) {
        rig.tap({rig.renderer.info().width / 2 + 200, y, false});
        if (!app.game().canSwitchToDrawOne()) break;
    }
    rig.shot(out, "06-klondike-draw1-after-switch");

    // Black and white cards.
    app.settings().colorMode = core::ColorMode::BlackAndWhite;
    app.saveSettings();
    app.showBoard();
    rig.settle();
    rig.shot(out, "07-klondike-black-and-white");
    app.settings().colorMode = core::ColorMode::Color;
    app.saveSettings();

    // Spiderette, after two deals.
    app.startNewGame(core::Variant::Spiderette);
    app.showBoard();
    rig.settle();
    rig.tap(centre(rig.view.stockRect(app.game())));
    rig.tap(centre(rig.view.stockRect(app.game())));
    rig.shot(out, "08-spiderette-two-deals");

    // A very long Spiderette column, to check squeezing.
    {
        core::Layout l;
        for (int i = 0; i < 6; ++i) l.tableau[0].push_back({static_cast<uint8_t>(i + 1), core::Suit::Clubs, false});
        for (int r = 13; r >= 1; --r) l.tableau[0].push_back({static_cast<uint8_t>(r), core::Suit::Hearts, true});
        l.tableau[0][18].suit = core::Suit::Spades;  // break the run so it isn't removed
        for (int c = 1; c < app.game().columns(); ++c) l.tableau[c].push_back({7, core::Suit::Diamonds, true});
        l.foundations[0] = {};
        app.game() = core::Game::withLayout(core::Variant::Spiderette, l, 1);
        app.showBoard();
        rig.settle();
        rig.shot(out, "09-spiderette-long-column");
    }

    // Spiderette with an empty column: the stock won't deal.
    {
        core::Layout l;
        for (int c = 0; c < 6; ++c) l.tableau[c].push_back({static_cast<uint8_t>(c + 2), core::Suit::Clubs, true});
        for (int i = 0; i < 7; ++i) l.stock.push_back({static_cast<uint8_t>(i + 1), core::Suit::Hearts, false});
        app.game() = core::Game::withLayout(core::Variant::Spiderette, l, 1);
        app.showBoard();
        rig.settle();
        rig.tap(centre(rig.view.stockRect(app.game())));
        rig.shot(out, "09b-spiderette-cant-deal");
        app.showBoard();
        rig.settle();
    }

    spiderShots(rig, out, "");

    // Double Klondike: a new deal, then a few cards drawn.
    app.game() = core::Game::newDoubleKlondike(77, 3);
    app.showBoard();
    rig.settle();
    rig.tap(centre(rig.view.stockRect(app.game())));
    rig.tap(centre(rig.view.stockRect(app.game())));
    rig.shot(out, "19-double-klondike");

    // Demon: a new deal, then a draw.
    app.game() = core::Game::newDemon(31, 3);
    app.showBoard();
    rig.settle();
    rig.tap(centre(rig.view.stockRect(app.game())));
    rig.shot(out, "20-demon");

    // Pyramid: a new deal, then a card turned and a free card picked up.
    app.game() = core::Game::newPyramid(5);
    app.showBoard();
    rig.settle();
    rig.tap(centre(rig.view.stockRect(app.game())));
    rig.tap(upper(rig.view.cardRect(app.game(), {core::PileKind::Tableau, 27}, 0), 20));
    rig.shot(out, "21-pyramid");

    // TriPeaks: a new deal, and after playing what the taps allow.
    app.game() = core::Game::newTriPeaks(12);
    app.showBoard();
    rig.settle();
    rig.shot(out, "23-tripeaks-start");
    for (int round = 0; round < 6; ++round) {
        bool moved = true;
        while (moved) {
            moved = false;
            for (int i = 27; i >= 0 && !moved; --i)
                if (app.game().canMove({core::PileKind::Tableau, i}, 0, {core::PileKind::Waste, 0})) {
                    const int before = app.game().moves();
                    Rect cr = rig.view.cardRect(app.game(), {core::PileKind::Tableau, i}, 0);
                    rig.tap(upper(cr, 20));
                    moved = app.game().moves() != before;
                    if (!moved) {
                        std::fprintf(stderr, "tripeaks: tap on place %d at (%d,%d) did nothing\n", i, cr.x + cr.w / 2, cr.y + 20);
                        return 1;
                    }
                }
        }
        rig.tap(centre(rig.view.stockRect(app.game())));
    }
    rig.shot(out, "24-tripeaks-play");

    // Golf: a new deal, and after playing what the taps allow.
    app.game() = core::Game::newGolf(12);
    app.showBoard();
    rig.settle();
    rig.shot(out, "25-golf-dealt");
    for (int round = 0; round < 6; ++round) {
        for (bool moved = true; moved;) {
            moved = false;
            for (int c = 0; c < 7 && !moved; ++c) {
                const core::Game& g = app.game();
                const auto& col = g.pile({core::PileKind::Tableau, c});
                if (col.empty() || !g.canMove({core::PileKind::Tableau, c}, static_cast<int>(col.size()) - 1, {core::PileKind::Waste, 0}))
                    continue;
                rig.tap(centre(rig.view.pileArea(g, {core::PileKind::Tableau, c})));
                moved = true;
            }
        }
        rig.tap(centre(rig.view.stockRect(app.game())));
    }
    rig.shot(out, "26-golf-play");

    // The newer games, as dealt.
    app.game() = core::Game::newYukon(5);
    app.showBoard();
    rig.settle();
    rig.shot(out, "27-yukon-dealt");
    app.game() = core::Game::newScorpion(5);
    app.showBoard();
    rig.settle();
    rig.shot(out, "28-scorpion-dealt");
    {  // Yukon and Scorpion with an empty column: the "K" hint (only a King may go there)
        core::Layout l;
        l.tableau[0] = {{13, core::Suit::Hearts, true}, {12, core::Suit::Hearts, true}};
        l.tableau[2] = {{5, core::Suit::Clubs, true}};
        app.game() = core::Game::withLayout(core::Variant::Scorpion, l, 1);
        app.showBoard();
        rig.settle();
        rig.shot(out, "28b-scorpion-empty-columns");
        app.game() = core::Game::withLayout(core::Variant::Yukon, l, 1);
        app.showBoard();
        rig.settle();
        rig.shot(out, "27b-yukon-empty-columns");
    }
    app.game() = core::Game::newFortyThieves(5);
    app.showBoard();
    rig.settle();
    rig.tap(centre(rig.view.stockRect(app.game())));  // one card onto the waste
    rig.shot(out, "29-fortythieves-dealt");

    // Rules pages, one per game (they must fit the screen).
    {
        const core::Variant all[] = {core::Variant::Klondike, core::Variant::DoubleKlondike, core::Variant::Spiderette,
                                     core::Variant::Spider, core::Variant::FreeCell, core::Variant::Demon,
                                     core::Variant::Pyramid, core::Variant::TriPeaks, core::Variant::Golf,
                                     core::Variant::Yukon, core::Variant::Scorpion, core::Variant::FortyThieves};
        int n = 0;
        for (core::Variant v : all) {
            app.push(std::make_unique<ui::RulesScreen>(app, v));
            rig.settle();
            rig.shot(out, "22-rules-" + std::to_string(n++));
            app.pop();
            rig.settle();
        }
    }

    // FreeCell: a new deal, then two cards in free cells and a run picked up.
    app.game() = core::Game::newFreeCell(2026);
    app.showBoard();
    rig.settle();
    rig.shot(out, "17-freecell-start");
    {
        core::Game& g = app.game();
        int moved = 0;
        for (int c = 0; c < 8 && moved < 2; ++c) {
            core::PileRef p{core::PileKind::Tableau, c};
            int top = static_cast<int>(g.pile(p).size()) - 1;
            if (top >= 0 && g.move(p, top, {core::PileKind::Cell, moved})) ++moved;
        }
        app.showBoard();
        rig.settle();
        // Pick up the longest movable run.
        core::PileRef best{core::PileKind::Tableau, 0};
        int bestIndex = -1, bestLen = 0;
        for (int c = 0; c < 8; ++c) {
            core::PileRef p{core::PileKind::Tableau, c};
            int n = static_cast<int>(g.pile(p).size());
            for (int i = 0; i < n; ++i)
                if (g.canPick(p, i) && n - i > bestLen) { best = p; bestIndex = i; bestLen = n - i; }
        }
        if (bestIndex >= 0) rig.tap(upper(rig.view.cardRect(g, best, bestIndex), 20));
        rig.shot(out, "18-freecell-play");
    }

    // A Klondike win: one move left.
    {
        core::Layout l;
        for (int s = 0; s < 4; ++s)
            for (int r = 1; r <= 13; ++r) l.foundations[s].push_back({static_cast<uint8_t>(r), static_cast<core::Suit>(s), true});
        core::Card k = l.foundations[3].back();
        l.foundations[3].pop_back();
        l.tableau[2].push_back(k);
        l.moves = 117;
        app.game() = core::Game::withLayout(core::Variant::Klondike, l, 3);
        app.game().switchToDrawOne();
        app.showBoard();
        rig.settle();
        Rect kr = rig.view.cardRect(app.game(), {core::PileKind::Tableau, 2}, 0);
        rig.tap(centre(kr));  // select
        rig.tap(centre(kr));  // tap again: goes to the foundation, game won
        rig.shot(out, "10-klondike-won");
    }

    // Draw 3 fan after one card of the latest draw has been played.
    {
        core::Game g2 = core::Game::newKlondike(21, 3);
        g2.deal();
        g2.deal();
        core::Layout l = g2.layout();
        // Take the top waste card off as if it had been played, keeping the card count right.
        core::Card played = l.waste.back();
        l.waste.pop_back();
        played.faceUp = true;
        l.foundations[0].push_back(played);
        l.wasteFan = 2;
        app.game() = core::Game::withLayout(core::Variant::Klondike, l, 3);
        app.showBoard();
        rig.settle();
        rig.shot(out, "05b-draw3-fan-after-one-played");
    }

    // Every rank, fully visible (two boards: A-7 and 8-K, alternating suits).
    for (int half = 0; half < 2; ++half) {
        core::Layout l;
        for (int c = 0; c < app.game().columns(); ++c) {
            int rank = half * 7 + c + 1;
            if (rank > 13) break;
            l.tableau[c].push_back({static_cast<uint8_t>(rank), static_cast<core::Suit>((c + half) % 4), true});
        }
        app.game() = core::Game::withLayout(core::Variant::Klondike, l, 3);
        app.showBoard();
        rig.settle();
        rig.shot(out, half == 0 ? "13-cards-A-7" : "14-cards-8-K");
    }

    // The bar's New button with a game in progress: the game list.
    app.startNewGame(core::Variant::Klondike);
    app.game().deal();
    app.showBoard();
    rig.settle();
    {
        const auto& g = rig.view.geometry();
        const int n = barButtons(app.game());
        rig.tap(centre(g.barSlot(1, n)));
        rig.shot(out, "11-new-game-list");
        rig.tap(centre(g.barSlot(1, n)));  // modal: ignored
        // Settings (last in the bar), from Klondike and from Spider.
        app.showBoard();
        rig.settle();
        rig.tap(centre(g.barSlot(n - 1, n)));
        rig.shot(out, "12-settings-klondike");
    }
    app.push(std::make_unique<ui::SettingsScreen>(app, core::Variant::Spider));
    rig.settle();
    rig.shot(out, "12b-settings-spider");
    app.pop();
    app.push(std::make_unique<ui::SettingsScreen>(app, core::Variant::FreeCell));
    rig.settle();
    rig.shot(out, "12c-settings-freecell");
    app.pop();
    app.push(std::make_unique<ui::SettingsScreen>(app, core::Variant::Golf));
    rig.settle();
    rig.shot(out, "12d-settings-golf");
    app.pop();
    app.push(std::make_unique<ui::SettingsScreen>(app, core::Variant::Scorpion));
    rig.settle();
    rig.shot(out, "12f-settings-scorpion");
    app.pop();
    app.push(std::make_unique<ui::SettingsScreen>(app, core::Variant::Klondike, true));
    rig.settle();
    rig.shot(out, "12e-settings-screen-and-power");
    return 0;
}

int fuzz(int taps, const std::string& assets) {
    std::mt19937 rng(7);
    int restarts = 0, partials = 0, moves = 0;
    auto rig = std::make_unique<Rig>(assets, "/tmp/solitaire-fuzz-data");
    for (int i = 0; i < taps; ++i) {
        if (rig->app->exitRequested() || !rig->app->top()) {  // "Exit" tapped: start again
            rig = std::make_unique<Rig>(assets, "/tmp/solitaire-fuzz-data");
            ++restarts;
        }
        int x = static_cast<int>(rng() % 1264), y = static_cast<int>(rng() % 1680);
        rig->tap({x, y, false});
        partials += 0;
        const auto& l = rig->app->game().layout();
        size_t n = l.stock.size() + l.waste.size();
        for (const auto& p : l.foundations) n += p.size();
        for (const auto& p : l.tableau) n += p.size();
        for (const auto& p : l.cells) n += p.size();
        n += l.reserve.size();
        const auto want = static_cast<size_t>(rig->app->game().cardCount());
        if (rig->app->hasGame() && n != want) { std::fprintf(stderr, "card count %zu after tap %d\n", n, i); return 1; }
        moves = rig->app->game().moves();
    }
    partials = rig->renderer.partials;
    std::printf("fuzz: %d taps, %d restarts, last game: %d moves, %d partial refreshes, no problems\n",
                taps, restarts, moves, partials);
    return 0;
}


// Plays real games through the touch interface: picks a legal move, taps where a player would
// (the card, then the destination), and checks the board matches the rules engine afterwards.
int play(int games, const std::string& assets, bool oneTap) {
    std::mt19937 rng(11);
    int moves = 0, deals = 0, wins = 0;
    for (int gi = 0; gi < games; ++gi) {
        Rig rig(assets, "/tmp/solitaire-play-data");
        rig.renderer.skipPixels = true;
        auto& app = *rig.app;
        app.settings().oneTapMoves = oneTap;
        app.saveSettings();
        static const core::Variant kinds[] = {core::Variant::Klondike, core::Variant::Spiderette, core::Variant::Spider,
                                              core::Variant::FreeCell, core::Variant::DoubleKlondike, core::Variant::Demon,
                                              core::Variant::Pyramid, core::Variant::TriPeaks, core::Variant::Golf,
                                              core::Variant::Yukon, core::Variant::Scorpion, core::Variant::FortyThieves};
        app.startNewGame(kinds[gi % 12]);
        app.showBoard();
        rig.settle();
        const auto& geo = rig.view.geometry();
        for (int step = 0; step < 400; ++step) {
            core::Game& g = app.game();
            if (g.isWon()) { ++wins; break; }
            using core::PileKind; using core::PileRef;
            std::vector<std::tuple<PileRef, int, PileRef>> legal;
            std::vector<PileRef> src = {{PileKind::Waste, 0}}, dst;
            for (int i = 0; i < app.game().columns(); ++i) { src.push_back({PileKind::Tableau, i}); dst.push_back({PileKind::Tableau, i}); }
            for (int i = 0; i < app.game().foundationCount(); ++i) { src.push_back({PileKind::Foundation, i}); dst.push_back({PileKind::Foundation, i}); }
            for (int i = 0; i < core::kFreeCells; ++i) { src.push_back({PileKind::Cell, i}); dst.push_back({PileKind::Cell, i}); }
            src.push_back({PileKind::Reserve, 0});
            dst.push_back({PileKind::Waste, 0});
            for (auto s : src)
                for (int k = 0; k < static_cast<int>(g.pile(s).size()); ++k)
                    if (g.canPick(s, k))
                        for (auto d : dst)
                            if (g.canMove(s, k, d)) legal.emplace_back(s, k, d);
            core::Game expected = g.withoutHistory();
            if (legal.empty() || (g.canDeal() && rng() % 4 == 0)) {
                if (!g.canDeal()) break;
                expected.deal();
                rig.tap(centre(rig.view.stockRect(g)));
                ++deals;
            } else {
                auto [s, k, d] = legal[rng() % legal.size()];
                // In one-tap mode the game chooses the destination itself.
                if (oneTap) {
                    auto best = g.bestDestination(s, k);
                    if (!best) continue;
                    d = *best;
                }
                expected.move(s, k, d);
                Rect cr = rig.view.cardRect(g, s, k);
                int n = static_cast<int>(g.pile(s).size());
                int strip = (k == n - 1) ? cr.h : rig.view.cardRect(g, s, k + 1).y - cr.y;
                if (s.kind == PileKind::Waste) strip = cr.h;
                rig.tap({cr.x + cr.w - 8, cr.y + std::min(strip / 2, 30), false});
                if (!oneTap) {
                    const auto& dp = g.pile(d);
                    Rect target = dp.empty() ? rig.view.pileArea(g, d)
                                             : rig.view.cardRect(g, d, static_cast<int>(dp.size()) - 1);
                    if (d.kind == PileKind::Tableau && dp.empty()) target.h = geo.cardH;
                    rig.tap(centre(target));
                }
                ++moves;
            }
            if (!(app.game().layout() == expected.layout())) {
                std::fprintf(stderr, "game %d step %d: board differs from the rules engine\n", gi, step);
                return 1;
            }
            if (app.game().isWon()) { ++wins; break; }
        }
    }
    std::printf("play (%s): %d games, %d moves and %d deals made by tapping, all matched the rules engine, %d won\n",
                oneTap ? "one-tap" : "select then place", games, moves, deals, wins);
    return 0;
}


// Second tap on a picked-up card: up to a foundation if possible, otherwise nothing at all.
int secondTap(const std::string& assets) {
    Rig rig(assets, "/tmp/solitaire-secondtap-data");
    auto& app = *rig.app;
    using core::PileKind;
    core::Layout l;
    l.tableau[0] = {{9, core::Suit::Clubs, true}};      // could go on the red 10, but not up
    l.tableau[1] = {{10, core::Suit::Hearts, true}};
    l.tableau[2] = {{1, core::Suit::Spades, true}};     // an Ace: goes up
    for (int c = 3; c < app.game().columns(); ++c) l.tableau[c] = {{13, core::Suit::Diamonds, true}};
    app.game() = core::Game::withLayout(core::Variant::Klondike, l, 3);
    app.showBoard();
    rig.settle();
    auto cardAt = [&](int col) { return centre(rig.view.cardRect(app.game(), {PileKind::Tableau, col}, 0)); };
    core::Layout before = app.game().layout();
    rig.tap(cardAt(0));
    rig.tap(cardAt(0));  // second tap: the 9 can't go up -> nothing changes
    bool unchanged = app.game().layout() == before;
    rig.tap(cardAt(1));  // still picked up, so this places the 9 on the 10
    bool stillSelected = app.game().pile({PileKind::Tableau, 1}).size() == 2;
    rig.tap(cardAt(2));
    rig.tap(cardAt(2));  // second tap on the Ace: up to a foundation
    bool aceUp = app.game().pile({PileKind::Tableau, 2}).empty() &&
                 app.game().pile({PileKind::Foundation, 0}).size() == 1;
    std::printf("second tap: no move when it can't go up: %s; card stays picked up: %s; Ace goes up: %s\n",
                unchanged ? "yes" : "NO", stillSelected ? "yes" : "NO", aceUp ? "yes" : "NO");
    return unchanged && stillSelected && aceUp ? 0 : 1;
}

int main(int argc, char** argv) {
    if (argc >= 4 && !std::strcmp(argv[1], "shots")) return shots(argv[2], argv[3]);
    if (argc >= 4 && !std::strcmp(argv[1], "landscape")) return landscape(argv[2], argv[3]);
    if (argc >= 3 && !std::strcmp(argv[1], "secondtap")) return secondTap(argv[2]);
    if (argc >= 4 && !std::strcmp(argv[1], "fuzz")) return fuzz(std::atoi(argv[2]), argv[3]);
    if (argc >= 4 && !std::strcmp(argv[1], "play")) return play(std::atoi(argv[2]), argv[3], argc > 4 && !std::strcmp(argv[4], "onetap"));
    std::fprintf(stderr, "usage: %s shots <out-dir> <assets> | fuzz <taps> <assets>\n", argv[0]);
    return 2;
}
