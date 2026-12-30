#include "core/settings.h"

#include <stdexcept>

#include "nlohmann/json.hpp"

namespace solitaire::core {

using nlohmann::json;

namespace {
const char* intervalName(ScreenRefreshInterval i) {
    switch (i) {
        case ScreenRefreshInterval::Every5: return "Every5";
        case ScreenRefreshInterval::Every10: return "Every10";
        case ScreenRefreshInterval::Every25: return "Every25";
        case ScreenRefreshInterval::Never: return "Never";
    }
    return "Every10";
}
ScreenRefreshInterval intervalFromName(const std::string& s) {
    if (s == "Every5") return ScreenRefreshInterval::Every5;
    if (s == "Every10") return ScreenRefreshInterval::Every10;
    if (s == "Every25") return ScreenRefreshInterval::Every25;
    if (s == "Never") return ScreenRefreshInterval::Never;
    throw std::runtime_error("invalid settings: screenRefreshInterval");
}
}  // namespace

std::string Settings::toJson() const {
    return json{{"schemaVersion", 1},
                {"colorMode", colorMode == ColorMode::Color ? "Color" : "BlackAndWhite"},
                {"screenRefreshInterval", intervalName(screenRefreshInterval)},
                {"klondikeDraw", klondikeDraw},
                {"spiderSuits", spiderSuits},
                {"freeCellAutoPlay", freeCellAutoPlay},
                {"spiderMixedRuns", spiderMixedRuns},
                {"golfWrap", golfWrap},
                {"bakersGame", bakersGame},
                {"scorpionDownColumns", scorpionDownColumns},
                {"scorpionWasp", scorpionWasp},
                {"turnScreen", turnScreen == TurnScreen::WithReader ? "reader"
                               : turnScreen == TurnScreen::Never    ? "never"
                                                                    : "button"},
                {"idleExitMinutes", idleExitMinutes},
                {"triPeaksWrap", triPeaksWrap},
                {"oneTapMoves", oneTapMoves}}
        .dump();
}

Settings Settings::fromJson(const std::string& text) {
    json j = json::parse(text);
    if (!j.is_object() || j.value("schemaVersion", 0) != 1)
        throw std::runtime_error("invalid settings: schemaVersion");
    Settings s;
    std::string mode = j.value("colorMode", std::string("Color"));
    if (mode == "Color") s.colorMode = ColorMode::Color;
    else if (mode == "BlackAndWhite") s.colorMode = ColorMode::BlackAndWhite;
    else throw std::runtime_error("invalid settings: colorMode");
    s.screenRefreshInterval = intervalFromName(j.value("screenRefreshInterval", std::string("Every10")));
    s.klondikeDraw = j.value("klondikeDraw", 3) == 1 ? 1 : 3;
    const int suits = j.value("spiderSuits", 4);
    s.spiderSuits = (suits == 1 || suits == 2) ? suits : 4;
    s.freeCellAutoPlay = j.value("freeCellAutoPlay", false);
    s.spiderMixedRuns = j.value("spiderMixedRuns", true);
    s.golfWrap = j.value("golfWrap", true);
    s.bakersGame = j.value("bakersGame", false);
    s.scorpionDownColumns = j.value("scorpionDownColumns", 4) == 3 ? 3 : 4;
    s.scorpionWasp = j.value("scorpionWasp", false);
    const std::string turn = j.value("turnScreen", std::string("button"));
    s.turnScreen = turn == "reader" ? TurnScreen::WithReader : turn == "never" ? TurnScreen::Never : TurnScreen::Button;
    s.idleExitMinutes = j.value("idleExitMinutes", 5);
    if (s.idleExitMinutes != 0 && s.idleExitMinutes != 2 && s.idleExitMinutes != 10) s.idleExitMinutes = 5;
    s.triPeaksWrap = j.value("triPeaksWrap", true);
    s.oneTapMoves = j.value("oneTapMoves", false);
    return s;
}

}  // namespace solitaire::core
