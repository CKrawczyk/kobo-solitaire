#pragma once
#include <string>

#include "fbink.h"
#include "platform/canvas_renderer.h"

namespace solitaire {

// Device backend: the shared canvas is pushed to the e-ink framebuffer via
// FBInk (fbink_print_raw_data + fbink_refresh). Owns the waveform choice and
// the ghosting policy: after kGhostingPartials partial refreshes, the next
// flushPartial is promoted to a flashing full refresh.
class FbinkRenderer : public CanvasRenderer {
public:
    ~FbinkRenderer() override;

    bool init(const std::string& assetsDir);

    DisplayInfo info() const override { return info_; }

    // How this model's touch panel is mounted, from FBInk's per-device data: swap the raw axes
    // first, then mirror x and/or y.
    struct TouchOrientation { bool swapXY = true, mirrorX = true, mirrorY = false; bool known = false; };
    TouchOrientation touchOrientation() const { return touch_; }
    // Nickel's screen was upside down (inverted portrait) when we started. FBInk then draws in
    // that orientation, but the touch panel still reports in the upright one.
    bool startedInverted() const { return startedInverted_; }
    // Show the picture at rotation `r` on the panel (see region_copy.h): 0/2 portrait, 1/3
    // landscape. info() then reports the turned size; the caller redraws everything.
    void setRotation(int r);
    int rotation() const { return rotation_; }
    void flushPartial(Rect r) override;
    void flushFull() override;
    void flushStatus(Rect r) override;
    void flushClean() override;
    void setGhostingInterval(int n) override;

private:
    void pushRegion(Rect r, bool flash);

    int fbfd_ = -1;
    bool startedInverted_ = false;
    int rotation_ = 0;
    int panelW_ = 0, panelH_ = 0;  // FBInk's view, as Kobo's reader had it
    DisplayInfo info_{};
    TouchOrientation touch_{};
    int partialCount_ = 0;
    int ghostingPartials_ = 12;  // set from settings/config at startup, if any

    // Snapshot of Nickel's screen taken in init(), restored on teardown.
    // Nickel is SIGSTOPped while we run (start.sh) and does not repaint on
    // SIGCONT, so we have to put its pixels back ourselves before exiting.
    FBInkDump nickelDump_{};
    bool haveNickelDump_ = false;
};

}  // namespace solitaire
