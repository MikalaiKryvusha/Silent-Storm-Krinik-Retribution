#include "dev_console.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace kr::web {
namespace {
struct Command {
  const char* name;
  const char* usage;
  const char* description;
  unsigned minArgs, maxArgs;
  bool needsWorld;
};
constexpr Command commands[] = {
    {"help", "help", "List registered engine commands", 0, 0, false},
    {"scene.state", "scene.state", "Read the live mission and campaign checkpoint", 0, 0, false},
    {"render.info", "render.info", "Read GPU surface dimensions, actor triangle counts and last drawn animation", 0, 0, true},
    {"scene.targets", "scene.targets", "List real camera targets and their world coordinates", 0, 0, true},
    {"camera.get", "camera.get", "Read the active camera; angles are radians", 0, 0, true},
    {"camera.set", "camera.set X Y Z ROD PITCH YAW [ROLL FOV]", "Set a perspective camera pose; FOV is in degrees", 6, 8, true},
    {"camera.move", "camera.move STRAFE FORWARD YAW PITCH ZOOM", "Apply the normal game camera movement", 5, 5, true},
    {"camera.frame", "camera.frame TARGET", "Point the camera at a named scene target", 1, 2048, true},
    {"camera.presets", "camera.presets", "List camera records referenced by the mission script", 0, 0, true},
    {"camera.preset", "camera.preset ID", "Apply an authored database camera to the live view", 1, 1, true},
    {"campaign.goals", "campaign.goals", "Read goals and task states in the current zone", 0, 0, true},
    {"campaign.goal", "campaign.goal ID", "Add a database goal to the current zone", 1, 1, true},
#ifdef KR_REFERENCE_ACTOR
    {"unit.get", "unit.get", "Read the controlled Entrance fighter's stance and action points", 0, 0, true},
    {"unit.stance", "unit.stance stand|crouch", "Change the active Entrance fighter's stance and read AP", 1, 1, true},
#endif
};
std::string quote(const std::string& value) {
  std::string out = "\"";
  for (const unsigned char c : value) {
    if (c == '"' || c == '\\') out += '\\';
    if (c < 32) {
      char escape[7];
      std::snprintf(escape, sizeof(escape), "\\u%04x", static_cast<unsigned>(c));
      out += escape;
    } else
      out += static_cast<char>(c);
  }
  return out + "\"";
}
std::string error(const std::string& message) { return "{\"ok\":false,\"error\":" + quote(message) + "}"; }
std::string ok(const std::string& data) { return "{\"ok\":true,\"value\":" + data + "}"; }
void point(std::ostream& out, const std::array<float, 3>& p) { out << '[' << p[0] << ',' << p[1] << ',' << p[2] << ']'; }
void camera(std::ostream& out, const MissionCamera& pose, bool perspective, float zoom) {
  out << "{\"projection\":" << quote(perspective ? "perspective" : "overview") << ",\"anchor\":";
  point(out, pose.anchor);
  out << ",\"pitch\":" << pose.pitch << ",\"yaw\":" << pose.yaw << ",\"roll\":" << pose.roll;
  if (perspective)
    out << ",\"rod\":" << pose.rod << ",\"fov\":" << pose.fov;
  else
    out << ",\"zoom\":" << zoom;
  out << '}';
}
bool number(const std::string& word, float& value) {
  char* end = nullptr;
  errno = 0;
  value = std::strtof(word.c_str(), &end);
  return end != word.c_str() && *end == 0 && errno != ERANGE && std::isfinite(value);
}
}

std::string runDeveloperMethod(const std::vector<std::string>& words, TerrainView& terrain,
                               const std::shared_ptr<IntroCampaign>& campaign, bool worldReady, unsigned frames,
                               std::array<unsigned, 2> surface, void (*actorChanged)()) {
  const auto name = words.empty() ? std::string("help") : words.front();
  const auto cmd = std::find_if(std::begin(commands), std::end(commands), [&](const auto& c) { return c.name == name; });
  if (cmd == std::end(commands)) return error("Unknown developer command: " + name);
  const auto argc = words.empty() ? 0 : words.size() - 1;
  if (argc < cmd->minArgs || argc > cmd->maxArgs) return error(cmd->usage);
  if (cmd->needsWorld && !worldReady) return error("Mission is not ready");
  std::ostringstream out;
  out << std::setprecision(9) << std::boolalpha;
  if (name == "help") {
    out << '[';
    for (const auto& c : commands) {
      if (&c != commands) out << ',';
      out << "{\"name\":" << quote(c.name) << ",\"usage\":" << quote(c.usage) << ",\"description\":" << quote(c.description)
          << ",\"needsWorld\":" << c.needsWorld << '}';
    }
    out << ']';
  } else if (name == "scene.state") {
    out << "{\"worldReady\":" << worldReady << ",\"frame\":" << frames << ",\"variant\":" << terrain.variant();
    if (campaign) {
      const auto s = campaignCheckpoint(*campaign);
      out << ",\"map\":" << s.map << ",\"scenario\":" << s.scenario << ",\"zone\":" << s.zone << ",\"template\":" << s.mission
          << ",\"difficulty\":" << s.difficulty << ",\"hero\":" << campaign->launch.hero << ",\"zonePassed\":" << s.zonePassed;
    }
    out << '}';
  } else if (name == "render.info") {
    out << "{\"surface\":[" << surface[0] << ',' << surface[1] << "],\"actorTriangles\":{";
    bool first = true;
    for (const auto& [unit, count] : terrain.actorTriangles()) {
      if (!first) out << ',';
      first = false;
      out << quote(unit) << ':' << count;
    }
    out << '}';
#ifdef KR_REFERENCE_ACTOR
    if (!campaign) out << ",\"clip\":" << terrain.actorClip() << ",\"progress\":" << terrain.actorProgress();
#endif
    out << '}';
  } else if (name == "scene.targets") {
    out << '{';
    bool first = true;
    for (const auto& [key, p] : terrain.inspectionTargets()) {
      if (!first) out << ',';
      first = false;
      out << quote(key) << ':';
      point(out, p);
    }
    out << '}';
  } else if (name == "camera.presets") {
    out << '[';
    bool first = true;
    for (const auto& [id, pose] : terrain.cameraPresets()) {
      if (!first) out << ',';
      first = false;
      out << "{\"id\":" << id << ",\"camera\":";
      camera(out, pose, true, 1);
      out << '}';
    }
    out << ']';
  } else if (name == "campaign.goals" || name == "campaign.goal") {
    if (!campaign) return error("Open a campaign first");
    if (argc) {
      int id = 0;
      char extra;
      std::istringstream input(words[1]);
      if (!(input >> id) || (input >> extra) || id <= 0) return error(cmd->usage);
      if (!addIntroGoal(*campaign, id)) return error("Unknown goal record");
    }
    out << '[';
    const auto goals = currentIntroGoals(*campaign);
    for (const auto& goal : goals) {
      if (&goal != goals.data()) out << ',';
      out << "{\"id\":" << goal.record << ",\"state\":" << goal.state << ",\"tasks\":[";
      for (const auto& task : goal.tasks) {
        if (&task != goal.tasks.data()) out << ',';
        out << "{\"id\":" << task.record << ",\"visible\":" << task.visible << ",\"state\":" << task.state << '}';
      }
      out << "]}";
    }
    out << ']';
#ifdef KR_REFERENCE_ACTOR
  } else if (name == "unit.stance" || name == "unit.get") {
    if (campaign) return error("The active actor controller is available in Entrance");
    if (argc) {
      if (words[1] != "stand" && words[1] != "crouch") return error(cmd->usage);
      terrain.setCrouched(words[1] == "crouch");
      if (actorChanged) actorChanged();
      if (terrain.crouching() != (words[1] == "crouch")) return error("The active fighter could not change stance");
    }
    out << "{\"stance\":" << quote(terrain.crouching() ? "crouch" : "stand") << ",\"ap\":" << terrain.actionPoints() << '}';
#endif
  } else {
    if (name == "camera.frame") {
      auto target = words[1];
      for (std::size_t i = 2; i < words.size(); ++i) target += " " + words[i];
      if (!terrain.frameTarget(target)) return error("Unknown scene target");
    } else if (name == "camera.preset") {
      int id = 0;
      char extra;
      std::istringstream input(words[1]);
      if (!(input >> id) || (input >> extra)) return error(cmd->usage);
      const auto found = terrain.cameraPresets().find(id);
      if (found == terrain.cameraPresets().end() || !terrain.setInspectionCamera(found->second)) return error("Unknown or invalid camera record");
    } else if (argc) {
      float v[8]{};
      for (std::size_t i = 0; i < argc; ++i)
        if (!number(words[i + 1], v[i])) return error(cmd->usage);
      if (name == "camera.move")
        terrain.moveCamera({v[0], v[1], v[2], v[3], v[4]});
      else {
        auto pose = terrain.inspectionCamera();
        pose.anchor = {v[0], v[1], v[2]};
        pose.rod = v[3];
        pose.pitch = v[4];
        pose.yaw = v[5];
        if (argc >= 7) pose.roll = v[6];
        if (argc == 8) pose.fov = v[7];
        if (!terrain.setInspectionCamera(pose)) return error("Invalid camera placement");
      }
    }
    camera(out, terrain.inspectionCamera(), terrain.perspectiveView(), terrain.overviewZoom());
  }
  return ok(out.str());
}
}
