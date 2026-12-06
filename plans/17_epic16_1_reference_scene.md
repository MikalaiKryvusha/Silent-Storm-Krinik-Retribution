# Plan 17 — Define the reference scene and input trace

> **Created:** 2026-12-06 · **Parent:** `plans/16_EPIC_engine_slice.md` phase 1 · **Status:** Loader traced 2026-12-06 03:19 +03:00. Default mission captured with camera input and crouch. Numerical camera coordinates, resource IDs and Lua/AI trace pending · **Outbound:** [native entry and input manifest](../researches/13_native_scene_entry.md)

## Goal and acceptance

Select one scene and one repeatable path via existing engine entry points. Parent anchor: “Выбрать контрольную сцену и сценарий ввода.”

- The manifest shall identify the exact source/data revisions, loader entry, permitted data location, required terrain, geometry, material, actor and Lua/AI dependencies. The committed manifest shall contain identifiers and hashes rather than bundled game archives.
- A native trace shall record the startup command, asset IDs, camera and actor state before and after the chosen input, an observed screenshot and the exit path. Mark precisely which input the reference stand lacks if the launch fails.
- The trace shall provide expected state changes for later browser assertions. Keep visual differences and state differences separately addressable.

## Steps and observation

- [x] Recheck the historical native `INTERMISSION` frame, config and harness log. Trace the separate native world loader and Lua host. Record required scene inputs in [the manifest](../researches/13_native_scene_entry.md).
- [ ] From the accepted baseline matrix choose a small scene the pinned native engine can load. Open the actual loader and Lua entry and record the selected files, record IDs and data boundaries.
- [ ] Replay the native sequence on the authorized local stand. Use the existing harness and capture the process window or another native frame route from `HOUSE_RULES.md`. Record before and after coordinates, commands and observed output.
- [ ] Store the scene manifest and repeatable action trace with the native report. Check that the selected scene exercises camera, animation and a tactical action. Document which conditions can be evaluated through the existing engine in the next browser phase.
