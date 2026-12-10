// Declarations for the retained Reconstruction startup-config loader.
// [TESTED: 2026-12-10 · browser startup config and missing-file control · testcases/reports/2026-12-10_browser_startup_config.md]
#pragma once

#include <string>

namespace NGlobal {
void LoadConfig(const std::string& path);
void ProcessCommand(const std::wstring& command);
}

namespace kr { namespace startup {
bool requestsMainMenu(const char* path);
}}
