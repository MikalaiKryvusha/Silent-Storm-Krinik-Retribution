// Accept the engine's menu command from the retained loader at browser startup.
// [TESTED: 2026-12-10 · browser startup config and missing-file control · testcases/reports/2026-12-10_browser_startup_config.md]
#include "startup-config.h"

#include "campaign-selection.h"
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

kr::startup::MenuState kr::startup::dispatchMenuCommand(const char* command) {
  static struct Menu {
    bool campaign = false;
    CampaignSelection selection;

    Menu() {
      for (const char* command : {"campaign", "cancel", "axis", "allies", "easy", "normal", "hard"}) {
        NGlobal::RegisterCmd(command, [](const std::string& name, const std::vector<std::wstring>&, void* context) {
          auto& menu = *static_cast<Menu*>(context);
          if (name == "campaign") {
            menu.campaign = true;
            menu.selection = {};
          } else if (name == "cancel") {
            menu.campaign = false;
          } else if (menu.campaign) {
            menu.selection.select(name);
          }
        }, this);
      }
    }
  } menu;

  NGlobal::ProcessCommand(NStr::ToUnicode(command));
  const auto side = menu.selection.eSide;
  const auto difficulty = menu.selection.eDifficulty;
  return {
    menu.campaign,
    side == CampaignSelection::SIDE_NONE ? "" : side == CampaignSelection::SIDE_AXIS ? "axis" : "allies",
    difficulty == CampaignSelection::DIF_EASY ? "easy" :
      difficulty == CampaignSelection::DIF_NORMAL ? "normal" : "hard",
  };
}
