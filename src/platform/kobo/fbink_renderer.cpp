#include "platform/log.h"
#include "platform/kobo/fbink_renderer.h"

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "fbink.h"
#include "platform/region_copy.h"

namespace solitaire {

namespace {
FBInkConfig baseConfig() {
    FBInkConfig cfg{};
    cfg.is_quiet = true;
    return cfg;
}
}  // namespace

FbinkRenderer::~FbinkRenderer() {
    if (fbfd_ >= 0) {
        // Leave the framebuffer as Nickel expects it. Nickel is frozen while
        // we run and does NOT repaint on SIGCONT, so restore the screen we
        // captured in init() with a flashing refresh; without this our last
        // frame stays on the panel until the user pokes a menu.
        if (haveNickelDump_) {
            FBInkConfig cfg = baseConfig();
            cfg.is_flashing = true;
            cfg.wfm_mode = WFM_GC16;
            if (fbink_restore(fbfd_, &cfg, &nickelDump_) != EXIT_SUCCESS)
                std::fprintf(stderr, "fbink_restore failed\n");
        } else {
            // No snapshot (dump failed, or sunxi): a blank page still beats a
            // stuck app frame.
            canvas_.fillRect({0, 0, canvas_.width(), canvas_.height()}, 0xFF, 0xFF, 0xFF);
            pushRegion({0, 0, canvas_.width(), canvas_.height()}, true);
        }
        fbink_close(fbfd_);
    }
    if (haveNickelDump_) fbink_free_dump_data(&nickelDump_);
}

bool FbinkRenderer::init(const std::string& assetsDir) {
    FBInkConfig cfg = baseConfig();
    fbfd_ = fbink_open();
    if (fbfd_ < 0) {
        std::fprintf(stderr, "fbink_open failed\n");
        return false;
    }
    if (fbink_init(fbfd_, &cfg) != EXIT_SUCCESS) {
        std::fprintf(stderr, "fbink_init failed\n");
        return false;
    }

    FBInkState state{};
    fbink_get_state(&cfg, &state);
    info_.width = static_cast<int>(state.view_width);
    info_.height = static_cast<int>(state.view_height);
    panelW_ = info_.width;
    panelH_ = info_.height;
    info_.dpi = static_cast<int>(state.screen_dpi);
    // Color panels (Kaleido: Libra/Clara Colour) run a 32bpp fb under Nickel;
    // mono devices run 8bpp.
    info_.color = state.bpp >= 24;
    touch_.swapXY = state.touch_swap_axes;
    touch_.mirrorX = state.touch_mirror_x;
    touch_.mirrorY = state.touch_mirror_y;
    touch_.known = true;
    // rotation_map: native fb rotation -> canonical one (0 upright, 1 clockwise, 2 upside down).
    const int canonical = state.current_rota < 4 ? state.rotation_map[state.current_rota] : 0;
    startedInverted_ = canonical == 2;
    if (solitaire::verbose()) std::fprintf(stderr, "screen: rotation native=%d canonical=%d gyro=%d\n", state.current_rota, canonical,
                 state.can_rotate);
    if (solitaire::verbose()) std::fprintf(stderr, "device: %s, touch swap=%d mirrorX=%d mirrorY=%d\n", state.device_name,
                 touch_.swapXY, touch_.mirrorX, touch_.mirrorY);

    // Snapshot Nickel's screen before we draw anything, so the destructor can
    // put it back. Skipped on sunxi SoCs (Elipsa/Sage): the fb there is
    // per-process, so a dump would only capture solid black.
    if (!state.is_sunxi) {
        if (fbink_dump(fbfd_, &nickelDump_) == EXIT_SUCCESS)
            haveNickelDump_ = true;
        else
            std::fprintf(stderr, "fbink_dump failed; will blank screen on exit instead\n");
    }

    return canvas_.init(info_.width, info_.height, assetsDir + "/DejaVuSans.ttf",
                        assetsDir + "/DejaVuSans-Bold.ttf");
}

void FbinkRenderer::pushRegion(Rect r, bool flash) {
    // Clamp to the canvas.
    if (r.x < 0) { r.w += r.x; r.x = 0; }
    if (r.y < 0) { r.h += r.y; r.y = 0; }
    if (r.x + r.w > canvas_.width()) r.w = canvas_.width() - r.x;
    if (r.y + r.h > canvas_.height()) r.h = canvas_.height() - r.y;
    if (r.w <= 0 || r.h <= 0) return;

    // Sub-image copy of the dirty region (RGBA), turned to sit on the panel. FBInk draws the way
    // Kobo's reader had its screen, so that is upside down too if the reader was.
    const int rot = (rotation_ + (startedInverted_ ? 2 : 0)) & 3;
    std::vector<unsigned char> sub = copyRegion(canvas_.pixels(), canvas_.width(), canvas_.height(), r, rot);

    FBInkConfig cfg = baseConfig();
    cfg.no_refresh = true;  // draw first, refresh explicitly below
    cfg.ignore_alpha = true;
    if (fbink_print_raw_data(fbfd_, sub.data(), r.w, r.h, sub.size(),
                             static_cast<short>(r.x), static_cast<short>(r.y),
                             &cfg) != EXIT_SUCCESS) {
        std::fprintf(stderr, "fbink_print_raw_data failed\n");
        return;
    }

    cfg.no_refresh = false;
    cfg.is_flashing = flash;
    cfg.wfm_mode = flash ? WFM_GC16 : WFM_AUTO;
    fbink_refresh(fbfd_, static_cast<uint32_t>(r.y), static_cast<uint32_t>(r.x),
                  static_cast<uint32_t>(r.w), static_cast<uint32_t>(r.h), &cfg);
}

void FbinkRenderer::setRotation(int r) {
    rotation_ = r & 3;
    const bool landscape = rotation_ & 1;
    info_.width = landscape ? panelH_ : panelW_;
    info_.height = landscape ? panelW_ : panelH_;
    if (canvas_.width() != info_.width || canvas_.height() != info_.height) canvas_.resize(info_.width, info_.height);
}

void FbinkRenderer::flushPartial(Rect r) {
    if (++partialCount_ >= ghostingPartials_) {
        // Ghosting policy: promote to a full flashing refresh (Constitution II).
        flushFull();
        return;
    }
    pushRegion(r, false);
}

void FbinkRenderer::flushFull() {
    partialCount_ = 0;
    pushRegion({0, 0, canvas_.width(), canvas_.height()}, true);
}

void FbinkRenderer::flushStatus(Rect r) { pushRegion(r, false); }  // not counted

void FbinkRenderer::flushClean() {
    // White, flashing, and wait for it to finish so the two updates aren't merged; then the
    // picture, flashing.
    FBInkConfig cfg = baseConfig();
    cfg.is_flashing = true;
    cfg.wfm_mode = WFM_GC16;
    cfg.bg_color = BG_WHITE;
    if (fbink_cls(fbfd_, &cfg, nullptr, false) == EXIT_SUCCESS) fbink_wait_for_complete(fbfd_, LAST_MARKER);
    flushFull();
}

void FbinkRenderer::setGhostingInterval(int n) {
    ghostingPartials_ = n > 0 ? n : INT_MAX;
}

}  // namespace solitaire
