# Krinik-Retribution — External structure map

> **The EXTERNAL map: what the project looks like from the outside** — directories, files and the
> dependencies between them. Companion: `PROJECT_ARCHITECTURE_INTERNAL_MAP.md` (the logic).
> **Living reference — never DONE-tagged.** *Planned* = written into the plan, not on disk yet.

---

## The tree

```
Krinik-Retribution/
├── GOAL.md · Krinik_Reforged_TZ_Stack_and_Plan.md   # the owner's originals (verbatim, commit af47732)
├── AGENT_GUIDE.md · PHILOSOPHY.md · *_FRAMEWORK.md  # KAIF canon (agent-facing, English)
├── STATUS.md · MASTER_PLAN.md · KAIF_FRAMEWORK.md   # owner-facing state and plan (Russian)
├── HOUSE_RULES.md                                    # local law: owner rules, machine dossier, tools table
├── CMakeLists.txt                                    # root build (core + tests | core + web)
├── AGENTS.md · .agents/skills/                       # shared entry rules and Codex skill copies
├── .codex/hooks.json                                 # Codex context, handover and verification hooks
├── .kimi-code/skills/                                # native Kimi skill copies
├── .kimi-code/mcp.json                               # Kimi MCP: KUIPS + REA + Context7 + Serena
├── package.json                                      # doctor, build/test, kimi:skills, kaif:*
├── tools/                                            # toolchain, build, doctor, Kimi skill/voice adapters
├── design/flow-map/flow-map.json                     # KUIPS screen-flow manifest (empty skeleton)
├── testcases/reports/                                # run reports and browser screenshots
├── plans/ ideas/ bugs/ researches/ interviews/ homeworks/ reports/   # KAIF knowledge dirs
├── .claude/settings.json · .mcp.json                 # legacy Claude wiring; Kimi does not read it
├── .kaif/                                            # KAIF machinery, hooks and skills-canonical/
├── core/ · tests/ · platform/web/ · web/             # working native + WASM/WebGPU vertical slice
├── upstream/                                         # separate Nival checkout used by the port; git-ignored
└── Silent-Storm-Reconstruction/ · silent-storm-port/ # owner's separate clones — git-ignored, not part of this repo
```

## What each part is

| Path | What it is | Depends on / references |
|------|-----------|-------------------------|
| `tools/toolchain.mjs` | tool paths, `KR_TOOLS` override, `emscriptenEnv()` | `D:\work\ai_sandbox\_tools`, Visual Studio 2022 |
| `tools/doctor.mjs` | `npm run doctor` — runs every tool, MCP handshakes | `tools/toolchain.mjs` |
| `tools/mcp-probe.mjs`, `tests/doctor_mcp.mjs` | MCP stdio preflight and lifecycle fixtures | Node child processes and the four local MCP servers |
| `tools/lint-adapters.mjs`, `.clang-format`, `.clang-tidy`, `port/.clang-format` | `npm run lint` for the authored browser and port adapters | LLVM tools, Emscripten front-end flags, pinned staged headers |
| `.mcp.json` | MCP servers for this project: `kuips`, `rea` | `D:\work\ai_sandbox\KUIPS`, `_tools\node24\rea`, `_tools\ghidra` |
| `.claude/settings.json` | KAIF hooks (16) + Superpowers marketplace/plugin | `.kaif/hooks/`, `_tools\superpowers` |
| `CMakeLists.txt` | working native/web root build; `core/`, `tests/`, `platform/web/` | Catch2 via FetchContent; Emscripten toolchain file |
| `core/tactical_grid.*`, `platform/web/grid_renderer.*` | map-cell addressing, WebGPU board and CSS-relative hit testing | platform renderer uses the core grid for cell bounds |
| `core/tactical_movement.*` | unit position, AP and orthogonal movement | shared grid bounds and cell coordinates |
| `port/codec-probe/`, `tools/test-port-codec.mjs` | pinned upstream codec staging and Win32/WASM parity probe | Reconstruction `third_party/zlib`, CMake, headless Chromium |
| `port/fileio-probe/`, `tools/test-port-fileio.mjs` | pinned FileIO read-only probe and shared Win32/Chromium archive cases | Reconstruction `FileIO` and `Misc/Basic2`, CMake, CTest, Chromium |
| `port/startup-config/` | startup config used by the Entrance browser build | Reconstruction `MiscDll/Commands.cpp`, string helpers and FileIO at the pinned revision |
| `tools/prepare-main-menu.py`, `web/engine-main-menu.*` | stage and present the original menu template, captions and logo at the browser entry | pinned `iMainMenu.cpp`, local `game.db` and MMP texture files |
| `port/lua-probe/`, `tools/test-port-lua.mjs` | Lua 4.0 interpreter probe for the same authored scripts in Win32 and Chromium | Reconstruction `Script/l*.cpp`, staged support from `FileIO` and `Misc` |
| `tools/stage-reconstruction.mjs`, `tools/wasm-probe.mjs`, `port/wasm-probe.cmake` | shared staging receipt and modular browser executable harness | pinned Git blobs, Emscripten, Playwright |
| `port/ngfx-reference/`, `tools/test-ngfx-reference.mjs` | authored WebGPU reference for an indexed register draw | headed Chromium, fixed geometry, GPU readback, Playwright |
| `port/ngfx-probe/`, `tools/test-ngfx-wasm.mjs` | first staged NGfx caller exercised through EmdawnWebGPU | Reconstruction `Main/GfxUtils`, authored solid-quad adapter, headed Chromium |
| `platform/web/webgpu_capability.*` | shared availability guard before adapter acquisition in both WASM entry points | Emscripten macro and browser `navigator.gpu` |
| `tools/export-native-props.py`, `platform/web/scenery_view.*`, `port/static-geometry/` | export saved ordinary scenery and draw the textured mesh instances with the terrain camera | local KRP1 list, pinned unskinned geometry and textures, shared `platform/web/scene_gpu_resources.*` |
| `tools/package-static-geometry.py` | build a local Win32 geometry package for Entrance scenery or the unit body parts in a native mission save | pinned Complete files and the native save reader in `tools/native_save.py` |
| `port/scene-squad/`, `tools/test-scene-squad.mjs` | parse a saved party manifest and run matching Win32 and browser WASM metadata cases | authored text fixtures and the shared WASM probe runner |
| `tools/prepare-mission-ui.py`, `web/native-hud.js` | stage and present the original lower mission panel in the local browser build | mission UI templates in `game.db`, local Nival textures, shared actor state and stance command |
| `.kimi-code/mcp.json` | four Kimi MCP servers | KUIPS, REA, Context7, Serena; requires a trusted workspace |
| `design/flow-map/` | KUIPS manifest of screens and transitions | KUIPS 1.3.1 |
| `design/concepts/` | verbatim local copies of the five SSKR design issues | [GitHub Issues #1–#5](https://github.com/MikalaiKryvusha/Silent-Storm-Krinik-Retribution/issues) |
| `design/layout-comparison/`, `tools/test-virtual-layout.mjs` | authored fixed and responsive UI comparison with bounds and input measurements | headless Chromium and Canvas 2D fixture |
| `tools/codex_token_usage.py` | per-session Codex token receipt for a day: model, calls, context per request (owner rule R4) | `~/.codex/sessions/YYYY/MM/DD/*.jsonl` `token_count` events |
| `tools/call-owner.mjs` | local spoken request to the owner or a WAV for verification | installed Silero + Glass, paths from `tools/toolchain.mjs` |
| `bugs/KAIF/` | tickets about defects of KAIF itself, delivered to the KAIF origin by `node .kaif/kaif-core.mjs report` | `.kaif/kaif.json` → `tracking: origin` |
| `assets-local/`, `tools/extract-raster-assets.py` | local, git-ignored archive of the game's raster assets: `raster/original`, `raster/png`, `raster/catalog.csv`, `raster/ui-textures.csv` (plan 29) | `upstream/Complete` MMP textures and cursors, `game.db` UITextures |
| `AUTHOR_STYLOMETRY.md` | owner's voice portrait (public snapshot) — git-ignored | copied from sibling projects |

## Cross-references & dependency rules

- `core/` depends on nothing in this repo; `platform/*` and `tests/` depend on `core/`.
- Tool paths: only `tools/toolchain.mjs` holds them; `HOUSE_RULES.md` §6 is the human table of the same facts.
- Machinery under `.kaif/` is not edited by hand — use `node .kaif/kaif-core.mjs` commands.
- The owner's originals (`GOAL.md`, the TZ) are never rewritten.

## Entry points

- [Developer console](docs/developer-console.md) — `npm run dev:game -- start axis` opens the persistent game; CLI, browser panel and MCP call the same registered methods.

- [Interactive port map](reports/port-map/index.html) — clickable coverage of the original game, pinned source trees and published game data. `reports/port-map/evidence.json` records scope and proof, `tools/build-port-map.py` rebuilds the offline page.

1. `STATUS.md` — where we are. 2. `HOUSE_RULES.md` — tools and machine. 3. `npm run doctor` — is the toolchain alive.
4. `AGENT_GUIDE.md` — how to work. 5. `MASTER_PLAN.md` — where we are going.

---

> Keep this map honest: when you add, move or rename a file/directory, or LEARN the tree differs, fix it in the same turn.
