// Accept the engine's menu command from the retained loader at browser startup.
// [TESTED: 2026-12-10 · browser startup config and missing-file control · testcases/reports/2026-12-10_browser_startup_config.md]
#include "startup-config.h"

#include "campaign-selection.h"
#include "console-compat.h"
#include "hero-selection.h"
#include "Misc/StrProc.h"
#include "MiscDll/Commands.h"

#include <fstream>

namespace {
bool loadPresets(int side, kr::startup::HeroPresets& output) {
  std::ifstream file("/hero-presets.txt");
  int id;
  kr::startup::HeroPresets presets;
  while (file >> id >> presets.pNationality1 >> presets.pNationality2 >> presets.pNationality3) {
    for (int& personage : presets.defaultPersesSet) file >> personage;
    if (!file) return false;
    if (id == side) {
      output = presets;
      return true;
    }
  }
  return false;
}
}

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
    bool hero = false;
    CampaignSelection selection;
    HeroPresets presets;
    HeroSelection selectedHero;

    Menu() {
      for (const char* command : {"campaign", "cancel", "axis", "allies", "easy", "normal", "hard",
                                  "next", "n1male", "n1female", "n2male", "n2female", "n3male", "n3female"}) {
        NGlobal::RegisterCmd(command, [](const std::string& name, const std::vector<std::wstring>&, void* context) {
          auto& menu = *static_cast<Menu*>(context);
          if (name == "campaign") {
            menu.campaign = true;
            menu.hero = false;
            menu.selection = {};
          } else if (name == "cancel") {
            if (menu.hero) {
              menu.hero = false;
              menu.selectedHero = {};
            } else {
              menu.campaign = false;
            }
          } else if (name == "next" && menu.campaign && !menu.hero && menu.selection.eSide != CampaignSelection::SIDE_NONE) {
            menu.hero = loadPresets(menu.selection.eSide, menu.presets);
            menu.selectedHero = {};
          } else if (menu.hero) {
            menu.selectedHero.select(name, &menu.presets);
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
    menu.hero,
    side == CampaignSelection::SIDE_NONE ? "" : side == CampaignSelection::SIDE_AXIS ? "axis" : "allies",
    difficulty == CampaignSelection::DIF_EASY ? "easy" :
      difficulty == CampaignSelection::DIF_NORMAL ? "normal" : "hard",
    side, menu.selection.difficultyRecord(), menu.selectedHero.pSelectedPers, menu.selectedHero.pNationality,
  };
}
