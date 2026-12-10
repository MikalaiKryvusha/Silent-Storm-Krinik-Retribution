// Browser host for the retained side-menu selection statements.
// [TESTED: 2026-12-10 · side, difficulty and reset through Chromium menu input · testcases/reports/2026-12-10_browser_main_menu.md]
#pragma once

#include <string>

namespace kr { namespace startup {
struct CampaignSelection {
  enum Side { SIDE_NONE, SIDE_AXIS, SIDE_ALLIES };
  enum Difficulty { DIF_EASY, DIF_HARD, DIF_NORMAL };

  bool select(const std::string& command);
  int difficultyRecord() const;

  Side eSide = SIDE_NONE;
  Difficulty eDifficulty = DIF_EASY;
};
}}
