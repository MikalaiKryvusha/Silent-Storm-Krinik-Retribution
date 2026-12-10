// Read-only indices from the native world's named objects and unit groups.
// [TESTED: 2026-12-10 · native world lookups through Lua in Chromium · testcases/reports/2026-12-10_browser_main_menu.md]
#pragma once

#include <cctype>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace kr {
struct SavedWorldIndex {
    std::unordered_map<std::string, std::uint32_t> namedUnits;
    std::unordered_map<int, std::vector<std::uint32_t>> unitGroups;
    std::unordered_map<int, std::vector<std::uint32_t>> playerUnits;
    std::optional<std::uint32_t> heroDeployPlace;
    std::unordered_map<std::string, std::array<float, 3>> waypointPositions;

    static std::string unitKey(const std::string& name) {
        const auto first = name.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return {};
        const auto last = name.find_last_not_of(" \t\r\n");
        std::string key(name.substr(first, last - first + 1));
        for (char& character : key) character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
        return key;
    }

    std::uint32_t unit(const std::string& name) const {
        const auto found = namedUnits.find(unitKey(name));
        return found == namedUnits.end() ? 0 : found->second;
    }
};
}
