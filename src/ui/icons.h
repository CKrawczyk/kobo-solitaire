#pragma once
// Line icons for the game's button bar, drawn as anti-aliased strokes so they stay sharp at any
// screen density. Shapes are defined on a 24x24 grid and scaled to the box.
#include "platform/renderer.h"

namespace solitaire::ui {

enum class Icon { Exit, New, Undo, DrawOne, Finish, Settings, Turn };

// Draws `icon` centred in `box` (scaled to the box's smaller side), lines `strokePx` wide.
void drawIcon(Renderer& r, Icon icon, Rect box, float strokePx, Gray shade);

}  // namespace solitaire::ui
