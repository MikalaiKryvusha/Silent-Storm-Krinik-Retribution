# Test run report — Entrance HUD in Full HD and 4K viewports

**Created:** 2026-12-10 15:27 +03:00 · **Run by:** Codex · **Build:** `2689589` with the HUD changes

## 1. Work

Verify the structured Russian HUD and its standard and large controls. [Epic 03](../../plans/03_EPIC_virtual_ui_pixels.md)

## 2. Contour

Windows 11 and headed Chromium. Viewports 1920×1080 and 3840×2160 CSS pixels at DPR 1. The 4K case is a browser viewport. Viewing distance and physical TV readability are outside this run.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10 15:25 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --hud` | 1 on the baseline, the separate AP element was missing. |
| 2026-12-10 15:26 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --hud` | 0 after rebuilding the local scene, four layout variants passed. |
| 2026-12-10 15:26 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --entrance` and `node tests/browser_mvp.mjs --cadence` | 0 each, localized commands and FPS scaling cases passed. |
| 2026-12-10 15:26 | `npm run build:web` and `node tools/lint-adapters.mjs` | 0 each. |

## 4. Checks

Hygiene: C++ formatting and static analysis passed.

Functional run: Opened the built scene at both target resolutions, inspected the actor and command bounds, activated large controls, clicked the stance command and read the output, then reloaded and checked the preserved scale.

| Case | Status | Observation |
|---|---|---|
| Standard controls, Full HD and 4K | pass | Separate lower-left AP at 30 CSS px, command at least 44 CSS px high, panels inside the viewport. |
| Large controls, Full HD and 4K | pass | AP at 39 CSS px, command 60 CSS px high, panels inside the viewport without overlapping. |
| Live state and localization | pass | Name and mode remained separate. AP changed from 53 to 52, with the localized label changing to «Встать». |
| Scale reload | pass | The large-controls button retained `aria-pressed=true`. |
| Physical 4K TV | skipped | The run measured a Playwright viewport. |

## 5. Found

- [Bug 11](../../bugs/11_DONE_actor_hud_fields_replaced.md) — the update removed the structured AP fields.

## 6. Traces

- `build/entrance-hud-1920x1080-standard.png` and `build/entrance-hud-1920x1080-large.png`
- `build/entrance-hud-3840x2160-standard.png` and `build/entrance-hud-3840x2160-large.png`

## 7. Verdict

Pass on the measured viewport and interaction cases.
