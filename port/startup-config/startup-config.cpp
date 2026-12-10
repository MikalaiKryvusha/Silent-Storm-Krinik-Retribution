// Accept the engine's menu command from the retained loader at browser startup.
// [TESTED: 2026-12-10 · browser startup config and missing-file control · testcases/reports/2026-12-10_browser_startup_config.md]
#include "startup-config.h"

namespace {
enum class Request { none, mainMenu, unsupported };
Request request = Request::none;
}

// The startup command names in the supplied data are ASCII. Preserve the bytes
// until the full engine command registry and its text conversion are connected.
namespace NStr {
void ToUnicode(std::wstring* result, const std::string& text) {
  result->clear();
  for (const unsigned char byte : text) result->push_back(byte);
}
}

void NGlobal::ProcessCommand(const std::wstring& command) {
  const auto first = command.find_first_not_of(L" \t\r");
  if (first == std::wstring::npos) return;
  const auto last = command.find_last_not_of(L" \t\r");
  const bool mainMenu = command.compare(first, last - first + 1, L"mainmenu") == 0;
  request = request == Request::none && mainMenu ? Request::mainMenu : Request::unsupported;
}

bool kr::startup::requestsMainMenu(const char* path) {
  request = Request::none;
  NGlobal::LoadConfig(path);
  return request == Request::mainMenu;
}
