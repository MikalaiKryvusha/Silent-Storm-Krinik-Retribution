# Krinik-Retribution — Internal architecture map

> **The INTERNAL map: the project's logical architecture** — the abstractions and how they interact.
> Where `PROJECT_STRUCTURE_EXTERNAL_MAP.md` says *where things live*, this says *how the system thinks*.
> **Living reference — never DONE-tagged.**
>
> State 2026-12-06. A small platform-independent core builds and passes native tests.
> The web adapter presents a selectable WebGPU board with a movable test unit and routes input into the core. This is a
> vertical slice, not the ported Silent Storm game. Rows marked *planned* describe later behavior.

---

## The core abstractions

| Abstraction | What it *is* (essence) | Responsibility |
|-------------|------------------------|----------------|
| Simulation core (`core/`) | platform-free C++20 library | input state, `TacticalGrid` cell addresses, and `TacticalUnit` movement and action points |
| Platform layer (`platform/web/`) | the adapter between core and one platform | entry point, main loop, mouse/touch → core commands, core state → renderer; one directory per platform |
| Renderer (WebGPU) | EmdawnWebGPU behind the platform layer | draws the original angled floor, walls, unit and reachable cells. Rendering and hit testing share one CSS-space projection. |
| Saved scenery renderer (`platform/web/scenery_view.*`) | grouped draws for saved unskinned objects | reads KRP1 transforms, places each model once, and shares the camera uniform and depth attachment with terrain and the actor |
| Web shell (`web/`) | thin HTML/JS around the WASM module | canvas, resize / devicePixelRatio, HUD DOM; Emscripten owns the input callbacks |
| Engine startup config (`port/startup-config/`) | pinned `NGlobal` command registry over the staged stdio FileIO | reads `start.cfg` and included configs in the Entrance WASM entry, then hands the registered `mainmenu` request to the browser host |
| Campaign launch (`platform/web/main.cpp`, `terrain_view.*`) | confirmed menu records retained across WebGPU initialization | rejects incomplete launch records and carries the selected hero, difficulty, first zone and intro script to the terrain loader |
| Toolchain registry (`tools/toolchain.mjs`) | the one machine-readable list of tool paths | every script imports paths from it; `tools/doctor.mjs` proves them |
| Standalone FileIO probe (`port/fileio-probe/`) | a standard C++ preamble around five staged upstream translation units | open the authored package through `CFileStream`, deserialize its index with `CStructureSaver`, read one record through `CPackageStream` |
| Standalone Lua probe (`port/lua-probe/`) | pinned upstream language VM behind a standard trace sink | queue an authored script, execute VM threads, inspect the numeric result or parser diagnostic |
| Standalone NGfx probe (`port/ngfx-probe/`) | staged generic register caller plus authored EmdawnWebGPU bindings | assemble the original quad indices, render into a selected offscreen register, wait for validation and read back pixels |
| Methodology layer (KAIF, `.kaif/`, skills, hooks) | the agent's operating framework | canon documents, rituals, refresh hooks, guards |
| UI design layer (KUIPS, `design/flow-map/`) | screen flow map outside the code | screens, transitions, states; built and shot by the `kuips` MCP |

## How they interact

```
web shell ──events──▶ platform layer ──commands──▶ simulation core
                         │   ▲                         │
                         │   └──── read-only state ────┘
                         └──snapshot──▶ renderer ──frames──▶ canvas (WebGPU)

scripts ──paths──▶ tools/toolchain.mjs ◀──proves── tools/doctor.mjs
```

## Invariants & rules of the model

- The simulation core includes no platform, browser or graphics-API header (the RULE in `AGENT_GUIDE.md`).
- The browser prototype stores its input viewport and pointer position in CSS pixels. DPR scales the WebGPU backing surface. The UI-wide logical-coordinate rule is in `HOUSE_RULES.md` R2.
- The browser reads the CSS viewport on input events. The optional FPS limit schedules WebGPU draws only. Animation samples elapsed monotonic time, and tactical commands update state through their input handlers. [Cadence run](testcases/reports/2026-12-10_browser_render_cadence.md)
- The tactical grid uses zero-based map cells and 64-bit row-major indices. Its dimensions are independent of camera, pointer and raster coordinates.
- Core movement and the browser's reachable-cell tint share `canStep`. The adapter dispatches a map cell from a primary mouse press or completed single-touch tap. A changed viewport at release discards the pending tap.
- The projected unit is picked before the ground beneath it. The renderer and hit test share the same silhouette geometry.
- The renderer never mutates game state; the same core state renders identically on any backend.
- JavaScript is a thin shell: no game rules in JS, no per-draw-call JS↔WASM traffic.
- A tool path appears in exactly one machine place — `tools/toolchain.mjs`.
- The standalone FileIO build exposes the stdio read path. Its staging removes the Win32 updater and rejects saved-object teardown, which is outside the package index contract of the fixture.
- The standalone browser probes instantiate one modular Emscripten program per case. The FileIO case writes its authored bytes to the virtual filesystem before `callMain`. Lua receives the authored script as a command argument.

## Key decisions embedded in the architecture

- `[AI]` Core/platform split by directory, enforced by includes (cheap to check, standard for multi-platform engines).
- `[AI]` WebGPU through emdawnwebgpu (Dawn's maintained `webgpu.h` for Emscripten) instead of the deprecated `-sUSE_WEBGPU`.
- `[OWNER]` C++ → WebAssembly → Emscripten + EmdawnWebGPU → WebGPU stack · `GOAL.md` → «Технологический стек» (commit `af47732`).
- `[AI]` The browser input slice records wheel `deltaY` with its `deltaMode` and pinch distance ratios as separate values; it does not invent a camera zoom mapping before a game scene exists. Source evidence and API details: `researches/03_browser_input_recon.md`.

---

> Keep this in sync with the real logic: when you LEARN how a part works, or see it differ from this map, the line
> here changes in the same turn. File/directory placement belongs in `PROJECT_STRUCTURE_EXTERNAL_MAP.md`.
