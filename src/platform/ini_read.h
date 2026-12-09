#pragma once
#include <string>

namespace solitaire {

// The value of key in [section] of an INI-style text (as in Kobo's settings file), or "" if absent.
// Section and key names match exactly; spaces around the value are dropped.
inline std::string iniValue(const std::string& text, const std::string& section, const std::string& key) {
    auto trim = [](std::string s) {
        const auto b = s.find_first_not_of(" \t\r");
        const auto e = s.find_last_not_of(" \t\r");
        return b == std::string::npos ? std::string() : s.substr(b, e - b + 1);
    };
    bool inSection = false;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        auto end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        const std::string line = trim(text.substr(pos, end - pos));
        pos = end + 1;
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line.front() == '[') {
            inSection = line.back() == ']' && line.substr(1, line.size() - 2) == section;
            continue;
        }
        if (!inSection) continue;
        const auto eq = line.find('=');
        if (eq != std::string::npos && trim(line.substr(0, eq)) == key) return trim(line.substr(eq + 1));
    }
    return "";
}

}  // namespace solitaire
