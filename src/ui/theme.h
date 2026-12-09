#pragma once
#include <string>

#include "core/settings.h"
#include "platform/renderer.h"

namespace solitaire::ui {

// Grayscale-first styles and DPI-relative metrics (Constitution II, FR-015).
// All geometry derives from DisplayInfo; nothing is hardcoded in pixels.
struct Theme {
    int dpi = 300;
    bool color = false;

    int touchTargetPx = 0;  // >= 9 mm (T009): ~106 px @300 dpi, ~75 px @212 dpi
    int pad = 0;            // outer screen margin
    int gap = 0;            // spacing between controls

    int titlePx = 0;   // screen titles
    int textPx = 0;    // buttons, labels
    int smallPx = 0;   // secondary text

    int statusH = 0;    // the clock and battery line along the top of the game screen
    int thinLine = 0;   // thin divider/grid line
    int thickLine = 0;  // emphasized divider/grid line

    std::string fontPath, fontBoldPath;

    int mm(double millimetres) const {
        int px = static_cast<int>(millimetres * dpi / 25.4 + 0.5);
        return px < 1 ? 1 : px;
    }
};

Theme makeTheme(const DisplayInfo& d, const std::string& assetsDir);

// Theme::color is the AND of hardware capability and player preference: a monochrome
// device still renders in grayscale even if the player selects "Color" (research.md #7).
void applyColorMode(Theme& theme, const DisplayInfo& display, core::ColorMode colorMode);

// Pushes the player's chosen ghosting-cleanup cadence into the renderer's existing
// setGhostingInterval contract (Never -> 0, per that contract's own "n <= 0 disables
// auto-promotion" semantics). No-op on backends without a ghosting concept.
void applyScreenRefreshInterval(Renderer& renderer, core::ScreenRefreshInterval interval);

}  // namespace solitaire::ui
