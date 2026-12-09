#pragma once
#include <string>

namespace solitaire::core {

// Colour: red suits drawn in red on colour screens. BlackAndWhite: red suits drawn as outlines.
enum class ColorMode { Color, BlackAndWhite };

// Ghosting-cleanup cadence: how many screen updates before an automatic full clearing refresh.
enum class ScreenRefreshInterval { Every5, Every10, Every25, Never };

class Settings {
public:
    ColorMode colorMode = ColorMode::Color;
    ScreenRefreshInterval screenRefreshInterval = ScreenRefreshInterval::Every10;
    int klondikeDraw = 3;  // draw mode for new Klondike games: 1 or 3
    int spiderSuits = 4;   // suits in new Spider games: 1, 2 or 4
    bool freeCellAutoPlay = false;
    bool spiderMixedRuns = true;    // Spiderette / Spider: any descending run moves, whatever its suits  // FreeCell: cards nothing could need go up by themselves
    bool oneTapMoves = false;  // tap a card to move it straight to its best place

    std::string toJson() const;
    static Settings fromJson(const std::string& text);  // throws on invalid input
};

}  // namespace solitaire::core
