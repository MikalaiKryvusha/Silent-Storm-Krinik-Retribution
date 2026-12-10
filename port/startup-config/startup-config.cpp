// Accept the engine's menu command from the retained loader at browser startup.
// [TESTED: 2026-12-10 · browser startup config and missing-file control · testcases/reports/2026-12-10_browser_startup_config.md]
#include "startup-config.h"
#include "dev-commands.h"

#include "campaign-selection.h"
#include "console-compat.h"
#include "hero-selection.h"
#include "Misc/StrProc.h"
#include "MiscDll/Commands.h"

#include <fstream>

namespace {
struct CampaignStart {
  int globalMap = 0;
  int scenario = 0;
  int zone = 0;
  int mission = 0;
  int variant = 0;
  int script = 0;
};

bool loadPresets(int side, kr::startup::HeroPresets& output, CampaignStart& start) {
  std::ifstream file("/hero-presets.txt");
  int id;
  kr::startup::HeroPresets presets;
  CampaignStart route;
  while (file >> id >> presets.pNationality1 >> presets.pNationality2 >> presets.pNationality3) {
    for (int& personage : presets.defaultPersesSet) file >> personage;
    file >> route.globalMap >> route.scenario >> route.zone >> route.mission >> route.variant >> route.script;
    if (!file) return false;
    if (id == side) {
      output = presets;
      start = route;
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

const char* kr::startup::dispatchDeveloperCommand(const char* line, DeveloperHandler handler) {
  struct Console {
    DeveloperHandler execute = nullptr;
    std::string result;
    NGlobal::CCmd command;
    Console() : command("sskrdev", [](const std::string&, const std::vector<std::wstring>& args, void* context) {
      auto& console = *static_cast<Console*>(context);
      std::vector<std::string> words;
      for (const auto& arg : args) words.push_back(NStr::ToAscii(arg));
      console.result = console.execute(words);
    }, this) {}
  };
  static Console console;
  console.execute = handler;
  console.result = R"({"ok":false,"error":"Command was not dispatched"})";
  NGlobal::ProcessCommand(NStr::ToUnicode(std::string("sskrdev ") + (line ? line : "")));
  return console.result.c_str();
}

kr::startup::MenuState kr::startup::dispatchMenuCommand(const char* command) {
  static struct Menu {
    bool campaign = false;
    bool hero = false;
    bool appearance = false;
    bool prepareIntro = false;
    CampaignSelection selection;
    HeroPresets presets;
    HeroSelection selectedHero;
    CampaignStart start;

    Menu() {
      for (const char* command : {"campaign", "cancel", "axis", "allies", "easy", "normal", "hard",
                                  "next", "n1male", "n1female", "n2male", "n2female", "n3male", "n3female", "play"}) {
        NGlobal::RegisterCmd(command, [](const std::string& name, const std::vector<std::wstring>&, void* context) {
          auto& menu = *static_cast<Menu*>(context);
          if (name == "campaign") {
            menu.campaign = true;
            menu.hero = false;
            menu.appearance = false;
            menu.selection = {};
            menu.start = {};
          } else if (name == "cancel") {
            if (menu.appearance) {
              menu.appearance = false;
            } else if (menu.hero) {
              menu.hero = false;
              menu.selectedHero = {};
              menu.start = {};
            } else {
              menu.campaign = false;
            }
          } else if (name == "next" && menu.campaign && !menu.hero && menu.selection.eSide != CampaignSelection::SIDE_NONE) {
            menu.hero = loadPresets(menu.selection.eSide, menu.presets, menu.start);
            menu.selectedHero = {};
          } else if (name == "play" && menu.hero && menu.selectedHero.pSelectedPers > 0) {
            menu.prepareIntro = menu.appearance;
            menu.appearance = true;
          } else if (menu.hero) {
            menu.selectedHero.select(name, &menu.presets);
          } else if (menu.campaign) {
            menu.selection.select(name);
          }
        }, this);
      }
    }
  } menu;

  menu.prepareIntro = false;
  NGlobal::ProcessCommand(NStr::ToUnicode(command));
  const auto side = menu.selection.eSide;
  const auto difficulty = menu.selection.eDifficulty;
  return {
    menu.campaign,
    menu.hero,
    menu.appearance,
    side == CampaignSelection::SIDE_NONE ? "" : side == CampaignSelection::SIDE_AXIS ? "axis" : "allies",
    difficulty == CampaignSelection::DIF_EASY ? "easy" :
      difficulty == CampaignSelection::DIF_NORMAL ? "normal" : "hard",
    side, menu.selection.difficultyRecord(), menu.selectedHero.pSelectedPers, menu.selectedHero.pNationality,
    menu.start.globalMap, menu.start.scenario, menu.start.zone, menu.start.mission,
    menu.start.variant, menu.start.script, menu.prepareIntro,
  };
}
