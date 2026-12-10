// Declarations for the retained Reconstruction startup-config loader.
// [TESTED: 2026-12-10 · browser startup config and missing-file control · testcases/reports/2026-12-10_browser_startup_config.md]
#pragma once

namespace kr { namespace startup {
bool requestsMainMenu(const char* path);

struct MenuState {
  bool campaign;
  const char* side;
  const char* difficulty;
};

MenuState dispatchMenuCommand(const char* command);
}}
