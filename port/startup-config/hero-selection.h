// Use the original hero-choice statements with the locally staged side presets.
// [TESTED: 2026-12-10 · hero preset, nationality and difficulty in Chromium · testcases/reports/2026-12-10_browser_main_menu.md]
#pragma once

#include <array>
#include <string>

namespace kr { namespace startup {
struct HeroPresets {
  int pNationality1 = 0;
  int pNationality2 = 0;
  int pNationality3 = 0;
  std::array<int, 6> defaultPersesSet{};
};

struct HeroSelection {
  void select(const std::string& command, const HeroPresets* pSide);

  int pNationality = 0;
  int pSelectedPers = 0;
};
}}
