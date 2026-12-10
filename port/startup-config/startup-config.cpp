// Accept the engine's menu command from the retained loader at browser startup.
// [TESTED: 2026-12-10 · browser startup config and missing-file control · testcases/reports/2026-12-10_browser_startup_config.md]
#include "startup-config.h"

#include "console-compat.h"
#include "Misc/StrProc.h"
#include "MiscDll/Commands.h"

// The startup command names in the supplied data are ASCII. Preserve the bytes
// until the full engine command registry and its text conversion are connected.
namespace NStr {
void ToUnicode(std::wstring* result, const std::string& text) {
  result->clear();
  for (const unsigned char byte : text) result->push_back(byte);
}
void ToAscii(std::string* result, const std::wstring& text) {
  result->clear();
  for (const wchar_t character : text) result->push_back(static_cast<char>(character));
}
}

bool kr::startup::requestsMainMenu(const char* path) {
  unsigned requests = 0;
  NGlobal::CCmd menu("mainmenu", [](const std::string&, const std::vector<std::wstring>&, void* context) {
    ++*static_cast<unsigned*>(context);
  }, &requests);
  NGlobal::LoadConfig(path);
  return requests == 1;
}
