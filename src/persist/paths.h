#pragma once
#include <string>

namespace solitaire::persist {

struct Paths {
    std::string dataDir;
    std::string game;      // dataDir/game.json
    std::string settings;  // dataDir/settings.json
};

// Resolution order: cliOverride > $SOLITAIRE_DATA_DIR > /mnt/onboard/.adds/solitaire
// (when it exists, i.e. on a Kobo) > ./solitaire-data. Creates the directory.
Paths resolveDataDir(const char* cliOverride);

}  // namespace solitaire::persist
