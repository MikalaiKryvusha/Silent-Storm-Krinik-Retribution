// Emscripten + EmdawnWebGPU vertical slice. Rendering reads core state but never mutates it.
// [TESTED: 2026-12-05 · native and headed WebGPU input · testcases/reports/2026-12-05_browser_input.md]
#include <emscripten.h>
#include <emscripten/html5.h>
#include <webgpu/webgpu_cpp.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "grid_renderer.h"
#include "kr_core.h"
#include "webgpu_capability.h"
#ifdef KR_ENGINE_STARTUP_CONFIG
#include "startup-config.h"
#endif
#ifdef KR_ENTRANCE_SCRIPT
#include "scene-script.h"
#endif
#ifdef KR_REFERENCE_MATERIAL
#include "terrain_material.h"
#elif defined(KR_REFERENCE_TERRAIN)
#include "terrain_view.h"
#ifdef KR_REFERENCE_ACTOR
#include "portrait_view.h"
#endif
#endif

namespace {

wgpu::Instance instance = wgpuCreateInstance(nullptr);
wgpu::Adapter adapter;
wgpu::Device device;
wgpu::Queue queue;
wgpu::Surface surface;
wgpu::TextureFormat surfaceFormat;
kr::PrototypeState state;
GridRenderer grid;
#ifdef KR_REFERENCE_MATERIAL
kr::web::TerrainMaterial material;
#elif defined(KR_REFERENCE_TERRAIN)
kr::web::TerrainView terrain;
std::optional<kr::web::CampaignLaunch> activeCampaign;
#ifdef KR_REFERENCE_ACTOR
kr::web::PortraitView portrait;
void updateActorControls() {
  EM_ASM({
    document.getElementById('scene-controls').hidden = false;
    document.getElementById('focus-actor').textContent = $0 ? 'Показать карту' : 'К бойцу';
    const stance = document.getElementById('change-stance');
    stance.textContent = $1 ? 'Встать' : 'Присесть';
    stance.dataset.targetPose = $1 ? 'stand' : 'crouch';
    stance.disabled = !$3;
    const state = document.getElementById('actor-state');
    document.getElementById('mission-camera').textContent = $5 ? 'Обзор' : 'Камера миссии';
    state.dataset.ap = String($2);
    state.dataset.mode = $4 ? 'realtime' : 'turn';
    document.getElementById('hud-actor-name').textContent = 'Фриц';
    document.getElementById('hud-actor-ap').textContent = String($2);
    document.getElementById('hud-turn-mode').textContent = $4 ? 'Реальное время' : 'Ход игрока';
  }, terrain.focused(), terrain.crouching(), terrain.actionPoints(), terrain.canChangeStance(), terrain.realTime(), terrain.missionCamera());
}
#endif
std::optional<double> lastTerrainTouchX;
double lastTerrainPinch = 0;

EM_BOOL onTerrainTouch(int type, const EmscriptenTouchEvent* event, void*) {
  const EmscriptenTouchPoint* contacts[2]{};
  int count = 0;
  for (int i = 0; i < event->numTouches && count < 2; ++i) {
    if (event->touches[i].onTarget) contacts[count++] = &event->touches[i];
  }
  if (type == EMSCRIPTEN_EVENT_TOUCHEND || type == EMSCRIPTEN_EVENT_TOUCHCANCEL || count == 0) {
    lastTerrainTouchX.reset();
    lastTerrainPinch = 0;
  } else if (count == 1) {
    if (type == EMSCRIPTEN_EVENT_TOUCHMOVE && lastTerrainTouchX) terrain.rotate((contacts[0]->targetX - *lastTerrainTouchX) * 0.008F);
    lastTerrainTouchX = contacts[0]->targetX;
    lastTerrainPinch = 0;
  } else {
    const double gap = std::hypot(contacts[0]->targetX - contacts[1]->targetX, contacts[0]->targetY - contacts[1]->targetY);
    if (type == EMSCRIPTEN_EVENT_TOUCHMOVE && gap > 0 && lastTerrainPinch > 0) terrain.zoom(std::log(gap / lastTerrainPinch));
    lastTerrainTouchX.reset();
    lastTerrainPinch = gap;
  }
  return EM_TRUE;
}
#endif
kr::TacticalUnit unit{{3, 2}, 3};
constexpr std::array kBlockedCells{kr::GridCell{3, 3}};
std::optional<kr::MovementRange> movementRange;
std::vector<kr::GridCell> lastRoute;
constexpr wgpu::Color kSceneBackground{0.035, 0.050, 0.059, 1.0};
std::optional<kr::GridCell> selectedCell;
double previousPinchDistance = 0.0;
constexpr double kTapSlopCssPixels = 8.0;
uint32_t configuredWidth = 0;
uint32_t configuredHeight = 0;
double renderFPS = 0;
double renderEpoch = 0;
double lastRenderSlot = -1;

struct CssSize {
  double width = 0.0;
  double height = 0.0;

  bool operator==(const CssSize&) const = default;
};

struct PendingTap {
  int x;
  int y;
  CssSize size;
};

std::optional<PendingTap> pendingTap;

CssSize canvasCssSize() {
  CssSize size;
  emscripten_get_element_css_size("#canvas", &size.width, &size.height);
  return size;
}

void setStatus(const char* stateName, const char* message) {
  EM_ASM({
    const status = document.getElementById('status');
    status.dataset.state = UTF8ToString($0);
    status.textContent = UTF8ToString($1);
  }, stateName, message);
}

void updateActionHud() {
  char message[80];
  const char* hint = unit.actionPoints > 0 ? "Choose a marked cell" : "No moves left";
  std::snprintf(message, sizeof(message), "AP %u · %s", unit.actionPoints, hint);
  setStatus("ready", message);
}

void selectCell(CssSize size, int x, int y) {
  // An input event may arrive before the first frame at the new viewport size.
  selectedCell = grid.hitTest(static_cast<int>(std::round(size.width)), static_cast<int>(std::round(size.height)),
                              x, y, unit.cell);
  if (!selectedCell) return;

  auto route = movementRange->pathTo(*selectedCell);
  if (!kr::tryRoute(grid.map(), unit, route, kBlockedCells)) return;

  lastRoute = std::move(route);
  movementRange.emplace(grid.map(), unit, kBlockedCells);
  updateActionHud();
}

EM_JS(void, publishInputEvidence,
      (unsigned pointerCount, unsigned wheelCount, double wheelDeltaY, unsigned wheelDeltaMode,
       unsigned pinchCount, double pinchFactor, float pointerX, float pointerY, int inputWidth, int inputHeight), {
    const data = document.getElementById('canvas').dataset;
    Object.assign(data, { pointerCount, wheelCount, wheelDeltaY, wheelDeltaMode,
                          pinchCount, pinchFactor, pointerX, pointerY, inputWidth, inputHeight });
  });

void updateInputEvidence() {
  publishInputEvidence(state.pointerCount, state.wheelCount, state.wheelDeltaY, state.wheelDeltaMode,
                       state.pinchCount, state.pinchFactor, state.pointerX, state.pointerY, state.width, state.height);
}

void setInputViewport(CssSize size) {
  kr::setViewport(state, static_cast<int>(std::round(size.width)), static_cast<int>(std::round(size.height)));
}

void configureSurface(CssSize size) {
  const auto [cssWidth, cssHeight] = size;
  const double scale = emscripten_get_device_pixel_ratio();
  const auto width = static_cast<uint32_t>(std::max(1.0, std::round(cssWidth * scale)));
  const auto height = static_cast<uint32_t>(std::max(1.0, std::round(cssHeight * scale)));
  // DOM pointer coordinates use CSS pixels. DPR applies only to the render surface.
  // [TESTED: 2026-12-06 · equal pointer response at DPR 1 and 2 · testcases/reports/2026-12-06_browser_dpr.md]
  if (width == configuredWidth && height == configuredHeight) return;

  wgpu::SurfaceConfiguration config{};
  config.device = device;
  config.format = surfaceFormat;
  config.usage = wgpu::TextureUsage::RenderAttachment;
  config.width = width;
  config.height = height;
  config.alphaMode = wgpu::CompositeAlphaMode::Auto;
  config.presentMode = wgpu::PresentMode::Fifo;
  surface.Configure(&config);
#ifdef KR_REFERENCE_TERRAIN
  terrain.resize(device, width, height);
#endif
  configuredWidth = width;
  configuredHeight = height;
  std::printf("[KR] canvas %u x %u (device scale %.2f)\n", width, height, scale);
}

EM_JS(double, readRenderFPS, (), {
  const target = document.getElementById('render-fps').valueAsNumber;
  return Number.isFinite(target) && target > 0 ? target : 0;
});

bool renderDue(double now) {
  const double target = readRenderFPS();
  if (target != renderFPS) {
    renderFPS = target;
    renderEpoch = now;
    lastRenderSlot = -1;
  }
  if (renderFPS == 0) return true;
  // Select an elapsed-time slot. When a display callback arrives late, draw the newest slot once.
  const double slot = std::floor((now - renderEpoch) * (renderFPS / 1000.0) + 1e-9);
  if (slot <= lastRenderSlot) return false;
  lastRenderSlot = slot;
  return true;
}

void renderFrame() {
  if (!device || !surface || !renderDue(emscripten_get_now())) return;
  const auto size = canvasCssSize();
  configureSurface(size);

  wgpu::SurfaceTexture current{};
  surface.GetCurrentTexture(&current);
  if (!current.texture) return;

  wgpu::RenderPassColorAttachment attachment{};
  attachment.view = current.texture.CreateView();
  attachment.loadOp = wgpu::LoadOp::Clear;
  attachment.storeOp = wgpu::StoreOp::Store;
  attachment.clearValue = kSceneBackground;

  wgpu::RenderPassDescriptor passDescriptor{};
  passDescriptor.colorAttachmentCount = 1;
  passDescriptor.colorAttachments = &attachment;
#ifdef KR_REFERENCE_TERRAIN
  wgpu::RenderPassDepthStencilAttachment depth{};
  depth.view = terrain.depth();
  depth.depthClearValue = 1.0F;
  depth.depthLoadOp = wgpu::LoadOp::Clear;
  depth.depthStoreOp = wgpu::StoreOp::Discard;
  passDescriptor.depthStencilAttachment = &depth;
#endif

  const wgpu::CommandEncoder encoder = device.CreateCommandEncoder();
  const wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&passDescriptor);
#ifdef KR_REFERENCE_MATERIAL
  material.draw(pass, configuredWidth, configuredHeight);
#elif defined(KR_REFERENCE_TERRAIN)
  terrain.draw(queue, pass, configuredWidth, configuredHeight);
#else
  grid.draw(queue, pass, static_cast<int>(std::round(size.width)), static_cast<int>(std::round(size.height)),
            selectedCell, unit, *movementRange, kBlockedCells, lastRoute);
#endif
  pass.End();
#ifdef KR_REFERENCE_ACTOR
  if (!activeCampaign) portrait.draw(device, queue, encoder);
#endif
  const wgpu::CommandBuffer commands = encoder.Finish();
  queue.Submit(1, &commands);
}

EM_BOOL onPointer(int type, const EmscriptenMouseEvent* event, void*) {
  const auto size = canvasCssSize();
  setInputViewport(size);
  kr::registerPointer(state, static_cast<float>(event->targetX), static_cast<float>(event->targetY));
  if (type == EMSCRIPTEN_EVENT_MOUSEDOWN && event->button == 0) {
    selectCell(size, event->targetX, event->targetY);
  }
  updateInputEvidence();
  return EM_TRUE;
}

EM_BOOL onWheel(int, const EmscriptenWheelEvent* event, void*) {
  setInputViewport(canvasCssSize());
  kr::registerWheel(state, event->deltaY, event->deltaMode);
  updateInputEvidence();
  return EM_TRUE;
}

EM_BOOL onTouch(int type, const EmscriptenTouchEvent* event, void*) {
  const auto size = canvasCssSize();
  setInputViewport(size);
  // onTarget selects active canvas contacts. numTouches can include a lifted finger.
  const EmscriptenTouchPoint* contacts[2]{};
  int count = 0;
  for (int i = 0; i < event->numTouches && count < 2; ++i) {
    if (event->touches[i].onTarget) contacts[count++] = &event->touches[i];
  }
  const bool moving = type == EMSCRIPTEN_EVENT_TOUCHMOVE;
  if (count > 0 && (moving || type == EMSCRIPTEN_EVENT_TOUCHSTART)) {
    kr::registerPointer(state, contacts[0]->targetX, contacts[0]->targetY);
  }
  // A second finger can land after the first. Only a completed single-touch tap may spend AP.
  if (type == EMSCRIPTEN_EVENT_TOUCHSTART) {
    pendingTap.reset();
    if (count == 1) pendingTap = PendingTap{contacts[0]->targetX, contacts[0]->targetY, size};
  } else if (moving && pendingTap && count == 1) {
    const double dx = static_cast<double>(contacts[0]->targetX) - pendingTap->x;
    const double dy = static_cast<double>(contacts[0]->targetY) - pendingTap->y;
    if (std::hypot(dx, dy) > kTapSlopCssPixels) pendingTap.reset();
  } else if (type == EMSCRIPTEN_EVENT_TOUCHEND) {
    if (pendingTap && count == 0 && size == pendingTap->size) {
      selectCell(pendingTap->size, pendingTap->x, pendingTap->y);
    }
    pendingTap.reset();
  } else if (type == EMSCRIPTEN_EVENT_TOUCHCANCEL) {
    pendingTap.reset();
  }
  double distance = 0.0;
  if (count == 2 && type != EMSCRIPTEN_EVENT_TOUCHCANCEL) {
    distance = std::hypot(static_cast<double>(contacts[0]->targetX) - contacts[1]->targetX,
                          static_cast<double>(contacts[0]->targetY) - contacts[1]->targetY);
    if (moving && previousPinchDistance > 0.0) {
      kr::registerPinch(state, distance / previousPinchDistance);
    }
  }
  previousPinchDistance = distance;
  updateInputEvidence();
  return type != EMSCRIPTEN_EVENT_TOUCHCANCEL;
}

[[maybe_unused]] void installInput() {
  setInputViewport(canvasCssSize());
  emscripten_set_mousemove_callback("#canvas", nullptr, true, onPointer);
  emscripten_set_mousedown_callback("#canvas", nullptr, true, onPointer);
  emscripten_set_wheel_callback("#canvas", nullptr, true, onWheel);
  emscripten_set_touchstart_callback("#canvas", nullptr, true, onTouch);
  emscripten_set_touchmove_callback("#canvas", nullptr, true, onTouch);
  emscripten_set_touchend_callback("#canvas", nullptr, true, onTouch);
  emscripten_set_touchcancel_callback("#canvas", nullptr, true, onTouch);
  updateInputEvidence();
}

void onDevice(wgpu::RequestDeviceStatus status, wgpu::Device value, wgpu::StringView message) {
  if (status != wgpu::RequestDeviceStatus::Success) {
    std::printf("[KR] RequestDevice failed: %.*s\n", static_cast<int>(message.length), message.data);
    setStatus("error", "WebGPU device request failed");
    return;
  }
  device = value;
  queue = device.GetQueue();
  queue.SetLabel("Krinik prototype queue");

  wgpu::EmscriptenSurfaceSourceCanvasHTMLSelector canvasDescriptor{};
  canvasDescriptor.selector = "#canvas";
  wgpu::SurfaceDescriptor surfaceDescriptor{};
  surfaceDescriptor.nextInChain = &canvasDescriptor;
  surface = instance.CreateSurface(&surfaceDescriptor);

  wgpu::SurfaceCapabilities capabilities{};
  surface.GetCapabilities(adapter, &capabilities);
  if (!capabilities.formatCount || !capabilities.formats) {
    setStatus("error", "WebGPU canvas has no supported surface format");
    return;
  }
  surfaceFormat = capabilities.formats[0];
#ifdef KR_REFERENCE_MATERIAL
  if (!material.initialize(device, surfaceFormat)) {
    setStatus("error", "Could not read terrain texture 1971");
    return;
  }
  configureSurface(canvasCssSize());
  setStatus("ready", "Terrain tile 79 · diffuse texture 1971");
#elif defined(KR_REFERENCE_TERRAIN)
  if (!terrain.initialize(device, surfaceFormat, activeCampaign ? &*activeCampaign : nullptr)) {
    setStatus("error", "Could not read the mission height field");
    return;
  }
  configureSurface(canvasCssSize());
  emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, false,
                                  [](int, const EmscriptenKeyboardEvent* key, void*) -> EM_BOOL {
                                    if (std::string_view(key->key) == "ArrowLeft")
                                      terrain.rotate(-0.15F);
                                    else if (std::string_view(key->key) == "ArrowRight")
                                      terrain.rotate(0.15F);
#ifdef KR_REFERENCE_ACTOR
                                    else if (!activeCampaign && (std::string_view(key->code) == "KeyC" || std::string_view(key->code) == "KeyX")) {
                                      terrain.setCrouched(std::string_view(key->code) == "KeyC");
                                      updateActorControls();
                                    }
#endif
                                    else
                                      return EM_FALSE;
                                    return EM_TRUE;
                                  });
  emscripten_set_wheel_callback("#canvas", nullptr, false,
                                [](int, const EmscriptenWheelEvent* event, void*) -> EM_BOOL {
                                  if (event->deltaY == 0) return EM_FALSE;
                                  terrain.zoom(event->deltaY < 0 ? 0.1F : -0.1F);
                                  return EM_TRUE;
                                });
  emscripten_set_mousemove_callback("#canvas", nullptr, false,
                                    [](int, const EmscriptenMouseEvent* event, void*) -> EM_BOOL {
                                      if (!(event->buttons & 3)) return EM_FALSE;
                                      terrain.rotate(event->movementX * 0.008F, -event->movementY * 0.008F);
                                      return EM_TRUE;
                                    });
  emscripten_set_contextmenu_callback("#canvas", nullptr, false,
                                      [](int, const EmscriptenMouseEvent*, void*) -> EM_BOOL { return EM_TRUE; });
  emscripten_set_touchstart_callback("#canvas", nullptr, false, onTerrainTouch);
  emscripten_set_touchmove_callback("#canvas", nullptr, false, onTerrainTouch);
  emscripten_set_touchend_callback("#canvas", nullptr, false, onTerrainTouch);
  emscripten_set_touchcancel_callback("#canvas", nullptr, false, onTerrainTouch);
  setStatus("ready", "Mission height field · drag to rotate · pinch or scroll to zoom");
  if (activeCampaign) {
    setStatus("ready", terrain.pendingIntroSequence() ? "Campaign intro terrain · sequence pending" : "Campaign intro terrain");
    EM_ASM({ document.getElementById('status').dataset.introVariant = String($0); }, activeCampaign->variant);
    if (terrain.pendingIntroSequence()) {
      EM_ASM({ window.dispatchEvent(new CustomEvent('kr-engine-sequence-ready', { detail: $0 })); },
             terrain.introSequenceRequest());
    }
  }
#ifdef KR_REFERENCE_ACTOR
  if (!activeCampaign) {
  setStatus("ready", "Entrance · drag to rotate · pinch or scroll to zoom");
  emscripten_set_click_callback("#focus-actor", nullptr, false, [](int, const EmscriptenMouseEvent*, void*) -> EM_BOOL {
    terrain.focusActor();
    updateActorControls();
    return EM_TRUE;
  });
  emscripten_set_click_callback("#change-stance", nullptr, false, [](int, const EmscriptenMouseEvent*, void*) -> EM_BOOL {
    terrain.setCrouched(!terrain.crouching());
    updateActorControls();
    return EM_TRUE;
  });
  emscripten_set_click_callback("#mission-camera", nullptr, false, [](int, const EmscriptenMouseEvent*, void*) -> EM_BOOL {
    terrain.toggleMissionCamera();
    updateActorControls();
    return EM_TRUE;
  });
  updateActorControls();
  }
#endif
#else
  grid.initialize(device, surfaceFormat);
  movementRange.emplace(grid.map(), unit, kBlockedCells);

  installInput();
  configureSurface(canvasCssSize());
  updateActionHud();
#endif
  std::printf("[KR] WebGPU ready\n");
  emscripten_set_main_loop(renderFrame, 0, false);
}

void onAdapter(wgpu::RequestAdapterStatus status, wgpu::Adapter value, wgpu::StringView message) {
  if (status != wgpu::RequestAdapterStatus::Success) {
    std::printf("[KR] RequestAdapter failed: %.*s\n", static_cast<int>(message.length), message.data);
    setStatus("error", status == wgpu::RequestAdapterStatus::Unavailable ? "No WebGPU adapter is available"
                                                                         : "WebGPU adapter request failed");
    return;
  }
  adapter = value;
  wgpu::DeviceDescriptor descriptor{};
  descriptor.SetUncapturedErrorCallback([](const wgpu::Device&, wgpu::ErrorType type, wgpu::StringView text) {
    std::printf("[KR] WebGPU error %d: %.*s\n", static_cast<int>(type), static_cast<int>(text.length), text.data);
  });
  adapter.RequestDevice(&descriptor, wgpu::CallbackMode::AllowSpontaneous, onDevice);
}

}  // namespace

#ifdef KR_REFERENCE_ACTOR
extern "C" EMSCRIPTEN_KEEPALIVE int kr_start_portrait(float x, float y, float z, float yaw, float pitch, float distance,
                                                      unsigned screenWidth, unsigned screenHeight,
                                                      unsigned cropWidth, unsigned cropHeight) {
  const kr::MissionCamera camera{{x, y, z}, distance, pitch, yaw, 0, 60, 0.1F, 300, {0, 0, 1, 1}, {}};
  return portrait.initialize(instance, adapter, device, camera, {screenWidth, screenHeight}, {cropWidth, cropHeight});
}
#endif

#ifdef KR_ENGINE_STARTUP_CONFIG
#ifdef KR_REFERENCE_TERRAIN
extern "C" EMSCRIPTEN_KEEPALIVE int kr_post_intro_interface_event(int request) {
  if (!terrain.queueIntroInterfaceEvent(request)) return 0;
  EM_ASM({ document.getElementById('status').dataset.introInterfaceEvent = String($0); }, request);
  return 1;
}
#endif

extern "C" EMSCRIPTEN_KEEPALIVE void kr_engine_menu_command(const char* command) {
#ifdef KR_REFERENCE_TERRAIN
  if (activeCampaign) return;
#endif
  const auto state = kr::startup::dispatchMenuCommand(command);
#ifdef KR_REFERENCE_TERRAIN
  const kr::web::CampaignLaunch launch{state.sideRecord, state.difficultyRecord, state.personage, state.nationality,
                                      state.globalMap, state.scenario, state.zone, state.mission, state.variant, state.script};
#endif
  std::string introError;
  bool introParsed = false;
  if (state.prepareIntro) {
#ifdef KR_ENTRANCE_SCRIPT
    if (launch.complete()) {
      introParsed = kr::parseCampaignIntro(launch.script, introError);
    } else {
      introError = "Campaign start is incomplete";
    }
#else
    introError = "Campaign Lua VM is unavailable";
#endif
  }
  EM_ASM({
    window.dispatchEvent(new CustomEvent('kr-engine-menu-state', { detail: {
      campaign: Boolean($0), hero: Boolean($1), appearance: Boolean($2),
      side: UTF8ToString($3), difficulty: UTF8ToString($4),
      sideRecord: $5, difficultyRecord: $6, personage: $7, nationality: $8,
      globalMap: $9, scenario: $10, zone: $11, mission: $12, variant: $13, script: $14
    } }));
  }, state.campaign, state.hero, state.appearance, state.side, state.difficulty, state.sideRecord,
     state.difficultyRecord, state.personage, state.nationality, state.globalMap, state.scenario,
     state.zone, state.mission, state.variant, state.script);
  if (state.prepareIntro) {
    EM_ASM({
      window.dispatchEvent(new CustomEvent('kr-engine-intro-result', { detail: {
        parsed: Boolean($0), error: UTF8ToString($1)
      } }));
    }, introParsed, introError.c_str());
  }
#ifdef KR_REFERENCE_TERRAIN
  if (introParsed && std::ifstream("/campaign-intro/" + std::to_string(launch.variant) + "/mission.sav")) {
    activeCampaign = launch;
    EM_ASM({ window.dispatchEvent(new Event('kr-engine-enter-world')); });
    setStatus("loading", "Loading campaign intro terrain…");
    instance.RequestAdapter(nullptr, wgpu::CallbackMode::AllowSpontaneous, onAdapter);
  }
#endif
}
#endif

int main() {
  if (!kr::web::hasWebGPU()) {
    setStatus("error", "WebGPU API is unavailable");
    return 0;
  }
#ifdef KR_ENGINE_STARTUP_CONFIG
  // The retained startup loader must request the menu before scene initialization.
  // [TESTED: 2026-12-10 · normal entry and missing-config control · testcases/reports/2026-12-10_browser_startup_config.md]
  if (!kr::startup::requestsMainMenu("/start.cfg")) {
    setStatus("error", "Engine startup did not request the main menu");
    return 0;
  }
  EM_ASM({ document.getElementById('status').dataset.engineStartup = 'mainmenu'; });
  if (!EM_ASM_INT({ return new URLSearchParams(location.search).get('scene') === 'entrance'; })) {
    setStatus("menu-loading", "Loading the main menu…");
    EM_ASM({ window.dispatchEvent(new Event('kr-engine-main-menu')); });
    return 0;
  }
#endif
  setStatus("loading", "Requesting WebGPU…");
  instance.RequestAdapter(nullptr, wgpu::CallbackMode::AllowSpontaneous, onAdapter);
  return 0;
}
