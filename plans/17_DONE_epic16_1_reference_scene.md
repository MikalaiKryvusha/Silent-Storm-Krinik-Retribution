# Plan 17 — Define the reference scene and input trace

> **Created:** 2026-12-06 · **Parent:** `plans/16_EPIC_engine_slice.md` phase 1 · **Status:** Authored Entrance scene selected; native reference and two fresh replays recorded · **Outbound:** [native entry and input manifest](../researches/13_native_scene_entry.md), [Entrance report](../testcases/reports/2026-12-06_native_entrance_scene.md)

## Goal and acceptance

Select one scene and one repeatable path via existing engine entry points. Parent anchor: “Выбрать контрольную сцену и сценарий ввода.”

- The manifest shall identify the exact source/data revisions, loader entry, permitted data location, required terrain, geometry, material, actor and Lua/AI dependencies. The committed manifest shall contain identifiers and hashes rather than bundled game archives.
- A native trace shall record the startup command, asset IDs, camera and actor state before and after the chosen input, an observed screenshot and the exit path. Mark precisely which input the reference stand lacks if the launch fails.
- The trace shall provide expected state changes for later browser assertions. Keep visual differences and state differences separately addressable.

## Steps and observation

- [x] Recheck the historical native `INTERMISSION` frame, config and harness log. Trace the separate native world loader and Lua host. Record required scene inputs in [the manifest](../researches/13_native_scene_entry.md).
- [x] Select authored Entrance variant 3845, template 2292 and script 60. Record the loader, local inputs, actor mesh/skeleton, material and animation IDs in the manifest. Retain `map -1` for the default-world baseline.
- [x] Replay the mission using `-Scene Entrance -SaveTrace`. Save the engine's own slot thumbnail, compare same-run native camera coordinates and read the first actor's state around the scripted crouch.
- [x] Record the scene manifest, before/idle/after trace, AI receipts and expected browser comparisons. Both observed sequences changed Fritz's active clip from 687 to 685.

## Decisions made without the owner

Selected Entrance because it reached its authored script and AI, produced a repeatable camera XY and retained the same actor across the stance change. Map -1 remains a separate initialization control.

## Completion

The native reference is verified on December 6, 2026. Runtime receipts, resource IDs, inputs, screen images and expected changes are documented in the linked Entrance report.
