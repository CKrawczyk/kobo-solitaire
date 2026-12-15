// Solitaire for Kobo: app entry point and main loop (adapted from kobo-minesweeper's).
#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <variant>

#include "platform/log.h"
#include "app_shell.h"
#include "persist/paths.h"
#include "ui/page.h"
#include "ui/theme.h"

#if defined(SOLITAIRE_BACKEND_SDL)
#include "platform/sdl/mouse_touch.h"
#include "platform/sdl/sdl_renderer.h"
#elif defined(SOLITAIRE_BACKEND_FBINK)
#include "platform/kobo/evdev_touch.h"
#include "platform/kobo/fbink_renderer.h"
#include "platform/kobo/frontlight.h"
#include "platform/kobo/nickel_nudge.h"
#include "platform/kobo/power_probe.h"
#endif

namespace {

volatile std::sig_atomic_t g_signalled = 0;
void onSignal(int) { g_signalled = 1; }  // save and exit (device sleep/power)

struct Options {
    int width = 1264, height = 1680, dpi = 300;  // Kobo Libra Colour geometry
    bool color = true;
    const char* dataDir = nullptr;
    const char* assetsDir = nullptr;
};

Options parseArgs(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        auto next = [&](int& out) { if (i + 1 < argc) out = std::atoi(argv[++i]); };
        if (!std::strcmp(argv[i], "--width")) next(o.width);
        else if (!std::strcmp(argv[i], "--height")) next(o.height);
        else if (!std::strcmp(argv[i], "--dpi")) next(o.dpi);
        else if (!std::strcmp(argv[i], "--gray")) o.color = false;
        else if (!std::strcmp(argv[i], "--data-dir") && i + 1 < argc) o.dataDir = argv[++i];
        else if (!std::strcmp(argv[i], "--assets") && i + 1 < argc) o.assetsDir = argv[++i];
    }
    return o;
}

std::string resolveAssetsDir(const Options& o) {
    if (o.assetsDir) return o.assetsDir;
    if (const char* env = std::getenv("SOLITAIRE_ASSETS_DIR"); env && *env) return env;
#if defined(SOLITAIRE_BACKEND_FBINK)
    return "/mnt/onboard/.adds/solitaire/assets";
#else
    return "dist/.adds/solitaire/assets";
#endif
}

}  // namespace

int main(int argc, char** argv) {
    Options opt = parseArgs(argc, argv);
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    std::string assets = resolveAssetsDir(opt);
    solitaire::persist::Paths paths = solitaire::persist::resolveDataDir(opt.dataDir);
    bool sdlQuit = false, sdlRedraw = false;

#if defined(SOLITAIRE_BACKEND_SDL)
    solitaire::SdlRenderer renderer;
    solitaire::ui::Theme theme =
        solitaire::ui::makeTheme({opt.width, opt.height, opt.dpi, opt.color}, assets);
    if (!renderer.init(opt.width, opt.height, opt.dpi, opt.color, theme.fontPath, theme.fontBoldPath)) {
        std::fprintf(stderr, "renderer init failed (fonts at %s?)\n", assets.c_str());
        return 1;
    }
    solitaire::MouseTouch touch(&sdlQuit, &sdlRedraw);
#elif defined(SOLITAIRE_BACKEND_FBINK)
    solitaire::FbinkRenderer renderer;
    if (!renderer.init(assets)) {
        std::fprintf(stderr, "FBInk init failed\n");
        return 1;
    }
    solitaire::ui::Theme theme = solitaire::ui::makeTheme(renderer.info(), assets);
    solitaire::EvdevTouch touch;
    auto orient = renderer.touchOrientation();
    if (!touch.init(renderer.info(), orient.swapXY, orient.mirrorX, orient.mirrorY)) {
        std::fprintf(stderr, "touch input init failed\n");
        return 1;
    }
    touch.setStartedUpsideDown(renderer.startedInverted());
#else
    (void)sdlQuit; (void)sdlRedraw; (void)paths; (void)assets;
    std::fprintf(stderr, "built without a backend (SOLITAIRE_BACKEND=none)\n");
    return 1;
#endif

#if defined(SOLITAIRE_BACKEND_SDL) || defined(SOLITAIRE_BACKEND_FBINK)
    solitaire::AppShell app(renderer, theme, paths, renderer.info());
#if defined(SOLITAIRE_BACKEND_FBINK)
    // Which way the picture sits on the panel (region_copy.h): TriPeaks is played in landscape,
    // everything else in portrait, each the way up the reader is held (from the tilt sensor; at the
    // start, portrait the way Kobo's reader was showing its screen). Taps are turned to match.
    int portraitPose = renderer.startedInverted() ? 2 : 0;
    int landscapePose = 1;
    auto applyRotation = [&]() {
        // The current game's variant, won or not (a won TriPeaks game keeps its "You won!" sideways).
        const bool wide = app.game().variant() == solitaire::core::Variant::TriPeaks;
        const int r = wide ? landscapePose : portraitPose;
        if (r == renderer.rotation()) return false;
        if (solitaire::verbose()) std::fprintf(stderr, "screen: rotation %d\n", r);
        renderer.setRotation(r);
        touch.setRotation(r);
        return true;
    };
    applyRotation();
#endif
    app.showStartScreen();
#if defined(SOLITAIRE_BACKEND_FBINK)
    applyRotation();  // a won game is replaced by a new one, which may want the other orientation
    // Frontlight: slide a finger up or down the left edge of the screen, as in Kobo's books.
    solitaire::Frontlight light;
    light.open();
    double lightLevel = light.originalPercent();  // the files can read back stale; see Frontlight::open
    solitaire::Rect lightBox{};
    auto lightShownUntil = std::chrono::steady_clock::time_point{};
    auto showLight = [&](int p) {
        const auto& t = app.theme();
        const auto d = renderer.info();
        // In the middle of the status line, between the clock and the battery, as Kobo's books do
        // (same place and size as BoardView's status line).
        const int w = t.mm(50), h = t.statusH;
        lightBox = {(d.width - w) / 2, 0, w, h};
        renderer.fillRect(lightBox, solitaire::Gray::White);
        solitaire::TextStyle st;
        st.sizePx = t.smallPx;
        st.shade = solitaire::Gray::Black;
        renderer.drawText(lightBox, "Brightness: " + std::to_string(p) + "%", st);
        renderer.flushStatus(lightBox);
        lightShownUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(1500);
    };
#endif
    app.consumeNavDirty();
    app.top()->draw();
    renderer.flushFull();

    const int kTimeoutMs = 20000;   // wakes the loop for housekeeping
    const int kSleepGapMs = 45000;  // wall-clock gap => the device slept

#if defined(SOLITAIRE_BACKEND_FBINK)
    // Nickel is paused while we run (start.sh), so it can't run its own sleep timer. Give control
    // back after a stretch with no taps (the game is saved): the "Exit when idle" setting, or
    // SOLITAIRE_IDLE_EXIT_SEC if set (0 disables), which wins.
    int64_t idleExitOverrideMs = -1;
    if (const char* v = std::getenv("SOLITAIRE_IDLE_EXIT_SEC"); v && *v) {
        int sec = std::atoi(v);
        idleExitOverrideMs = sec > 0 ? static_cast<int64_t>(sec) * 1000 : 0;
    }
    auto idleExitMs = [&]() -> int64_t {
        if (idleExitOverrideMs >= 0) return idleExitOverrideMs;
        return static_cast<int64_t>(app.settings().idleExitMinutes) * 60000;
    };
#else
    auto idleExitMs = []() -> int64_t { return 0; };
#endif
    auto lastWall = std::chrono::system_clock::now();
    auto lastTap = std::chrono::steady_clock::now();
    const auto started = std::chrono::steady_clock::now();
    bool idleExited = false;

#if defined(SOLITAIRE_BACKEND_FBINK)
    // Power test (SOLITAIRE_POWER_TEST=1 in start.sh): logs to power-log.csv every 30 seconds while
    // stepping through three phases of SOLITAIRE_POWER_TEST_MIN minutes each (default 10): the tilt
    // sensor at its usual sampling interval, at a slow one, and switched off. No idle exit meanwhile.
    std::unique_ptr<solitaire::PowerProbe> probe;
    long normalDelay = -1, slowDelay = -1;
    int testPhase = -1;
    int64_t phaseMs = 10 * 60000;
    const auto testStart = std::chrono::steady_clock::now();
    auto nextLog = testStart;
    if (const char* v = std::getenv("SOLITAIRE_POWER_TEST"); v && *v == '1') {
        if (const char* m = std::getenv("SOLITAIRE_POWER_TEST_MIN"); m && std::atoi(m) > 0)
            phaseMs = static_cast<int64_t>(std::atoi(m)) * 60000;
        probe = std::make_unique<solitaire::PowerProbe>(paths.dataDir + "/power-log.csv");
        probe->setSensorDir(touch.sensorDir());
        normalDelay = touch.sensorDelay();
        // One sample a second, in the driver's units (nanoseconds if the usual value is that big).
        slowDelay = normalDelay >= 1000000 ? 1000000000L : 1000;
        idleExitOverrideMs = 0;
        if (solitaire::verbose())
            std::fprintf(stderr, "power test: sensor delay %ld, slow %ld, %lld min a phase\n", normalDelay,
                         slowDelay, static_cast<long long>(phaseMs / 60000));
    }
    // The tilt sensor runs only when the screen is to turn with the reader (it costs power).
    auto followSensor = [&]() {
        return app.settings().turnScreen == solitaire::core::Settings::TurnScreen::WithReader;
    };
    auto phaseName = [&](int p) {
        return p == 0 ? std::string("tilt normal") : p == 1 ? std::string("tilt slow")
             : p == 2 ? std::string("tilt off") : std::string("finished");
    };
#endif

    while (!app.exitRequested() && !g_signalled && !sdlQuit && app.top()) {
        // Wake by the next minute so the status line's clock turns over on time.
        const auto sinceEpochMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                                      std::chrono::system_clock::now().time_since_epoch()).count();
        const int toNextMinute = static_cast<int>(60000 - sinceEpochMs % 60000) + 200;
        int waitMs = std::min(kTimeoutMs, toNextMinute);
#if defined(SOLITAIRE_BACKEND_FBINK)
        if (lightBox.w > 0) {  // take the brightness box away shortly after the finger stops
            const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
                                  lightShownUntil - std::chrono::steady_clock::now()).count();
            if (left <= 0) {
                app.top()->draw();
                renderer.flushStatus(lightBox);
                lightBox = {};
            } else {
                waitMs = std::min(waitMs, static_cast<int>(left) + 20);
            }
        }
#endif
#if defined(SOLITAIRE_BACKEND_FBINK)
        if (probe) {
            const auto nowT = std::chrono::steady_clock::now();
            const int64_t inMs = std::chrono::duration_cast<std::chrono::milliseconds>(nowT - testStart).count();
            const int p = static_cast<int>(std::min<int64_t>(inMs / phaseMs, 3));
            if (p != testPhase) {
                testPhase = p;
                if (p == 0 || p == 3) {
                    touch.setTiltEnabled(p == 0 || followSensor());
                    if (normalDelay > 0) touch.setSensorDelay(normalDelay);
                } else if (p == 1) {
                    touch.setSensorDelay(slowDelay);
                } else {
                    touch.setTiltEnabled(false);
                }
                if (solitaire::verbose()) std::fprintf(stderr, "power test: %s\n", phaseName(p).c_str());
            }
            if (nowT >= nextLog) {
                const int64_t idleS = std::chrono::duration_cast<std::chrono::seconds>(nowT - touch.lastActivity()).count();
                probe->sample(phaseName(testPhase), "idle " + std::to_string(idleS) + "s");
                nextLog += std::chrono::seconds(30);
            }
            const auto toLog = std::chrono::duration_cast<std::chrono::milliseconds>(nextLog - nowT).count();
            waitMs = std::max(1, std::min(waitMs, static_cast<int>(toLog) + 5));
            if (testPhase == 3) touch.setTiltEnabled(followSensor());
        } else {
            touch.setTiltEnabled(followSensor());  // the setting may have just changed
        }
#endif
        auto event = touch.waitForEvent(waitMs);
#if defined(SOLITAIRE_BACKEND_FBINK)
        if (touch.powerPressed()) {  // always a way out, whatever the touch calibration
            if (solitaire::verbose()) std::fprintf(stderr, "power button: saving and exiting\n");
            break;
        }
        if (auto pose = touch.takePoseChange()) {
            (*pose & 1 ? landscapePose : portraitPose) = *pose;
            if (applyRotation()) {
                app.top()->draw();
                renderer.flushFull();
                lastTap = std::chrono::steady_clock::now();  // turning the reader counts as activity
            }
            continue;
        }
#endif
        std::optional<solitaire::Tap> tap;
        if (event)
            if (auto* t = std::get_if<solitaire::Tap>(&*event)) tap = *t;

        auto now = std::chrono::steady_clock::now();
        auto nowWall = std::chrono::system_clock::now();
        int64_t wallMs = std::chrono::duration_cast<std::chrono::milliseconds>(nowWall - lastWall).count();
        lastWall = nowWall;
        bool slept = wallMs > kTimeoutMs + kSleepGapMs || wallMs < 0;

        if (slept || sdlRedraw) {  // the sleep screen may have covered us
            sdlRedraw = false;
            app.top()->draw();
            renderer.flushFull();
        }

        if (tap) {
            lastTap = now;
#if defined(SOLITAIRE_BACKEND_FBINK)
            // The turn button at the end of the status line (Settings › Screen and power › Turn the
            // screen: With a button): half a turn, whatever screen is showing.
            if (solitaire::ui::showTurnButton(app) &&
                solitaire::ui::turnButtonRect(theme, renderer.info().width).contains({tap->x, tap->y})) {
                (renderer.rotation() & 1 ? landscapePose : portraitPose) ^= 2;
                if (applyRotation()) {
                    app.top()->draw();
                    renderer.flushFull();
                }
                continue;
            }
#endif
            app.top()->onTap(*tap);
            app.releaseRetired();
        } else if (event) {
            lastTap = now;  // drags and other touches still count as activity
#if defined(SOLITAIRE_BACKEND_FBINK)
            // A drag that started at the left edge sets the frontlight: up brighter, down dimmer;
            // sliding most of the screen's height goes from off to full.
            if (auto* g = std::get_if<solitaire::core::GestureEvent>(&*event);
                g && g->kind == solitaire::core::GestureKind::PanStep && light.available() &&
                g->startX < app.theme().mm(12)) {
                if (lightLevel < 0) lightLevel = light.percent();
                lightLevel -= g->dyPx * 100.0 / (renderer.info().height * 0.7);
                lightLevel = std::max(0.0, std::min(100.0, lightLevel));
                const int p = static_cast<int>(lightLevel + 0.5);
                if (p != light.percent()) light.setPercent(p);
                showLight(p);
            }
#endif
        } else {
            if (app.top()) app.top()->onTick(0);  // e.g. the clock and battery line
#if defined(SOLITAIRE_BACKEND_FBINK)
            if (touch.lastActivity() > lastTap) lastTap = touch.lastActivity();
#endif
            int64_t idleMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTap).count();
            if (idleExitMs() > 0 && idleMs >= idleExitMs()) {
                if (solitaire::verbose()) std::fprintf(stderr, "idle-exit after %lld ms\n", static_cast<long long>(idleMs));
                idleExited = true;
                app.requestExit();
            }
        }

        bool redraw = app.consumeNavDirty();
#if defined(SOLITAIRE_BACKEND_FBINK)
        if (app.top() && applyRotation()) redraw = true;  // a new game may want the other orientation
#endif
        if (redraw) {
            if (!app.top()) break;
            app.top()->draw();
            if (app.consumeNewGame()) renderer.flushClean();  // clear every trace of the game list
            else renderer.flushFull();  // screen change: clean full refresh
        }
    }

    // Never lose progress.
    if (app.hasGame()) app.saveGame();
    app.saveSettings();
#if defined(SOLITAIRE_BACKEND_FBINK)
    light.restore();  // as Kobo's reader had it (its own setting would disagree otherwise)
#endif
#if defined(SOLITAIRE_BACKEND_FBINK)
    // Leaving with Exit after a long game: make sure Kobo's reader doesn't take the time we spent
    // here as idle time and go straight to sleep. Not after the power button or sleep cover (it
    // should sleep), nor after the idle exit (nobody is there). SOLITAIRE_KEEP_AWAKE=0 turns it off.
    const auto playedSec =
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - started).count();
    const char* keep = std::getenv("SOLITAIRE_KEEP_AWAKE");
    if (app.exitRequested() && !idleExited && !touch.powerPressed() && !(keep && *keep == '0') && playedSec >= 60)
        solitaire::nudgeNickelAwake();
#endif
    return 0;
#endif
}
