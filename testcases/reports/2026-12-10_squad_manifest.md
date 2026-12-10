# Test run report — Squad manifest reader in Win32 and Chromium

**Created:** 2026-12-10 15:22 +03:00 · **Run by:** Codex · **Build:** `fb0acb4` with the runnable squad probe

## 1. Work

Restore the standalone squad diagnostic and compare decoded records in native and browser builds. [Plan 28](../../plans/28_epic16_2_browser_entrance.md)

## 2. Contour

Windows 11 and MSVC Win32, Emscripten WASM in Chromium. The fixtures are text records authored for the probe. No meshes, textures or game save files are required by the diagnostic.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10 15:20 | `cmake -S port/scene-squad -B build/squad-probe-red -G 'Visual Studio 17 2022' -A Win32 @stageArgs` | 1 on the baseline, CMake could not find `probe.cpp`. The stage arguments came from the existing browser build cache. |
| 2026-12-10 15:21 | `node tools/test-scene-squad.mjs` | 0, built both probes and passed 8 cases per platform. |
| 2026-12-10 15:22 | `node tools/test-scene-squad.mjs` | 0 on repeat, with matching receipts across both runtimes. |

## 4. Checks

Hygiene: Configured and built the two standalone targets.

Functional run: Loaded authored files through the diagnostic entry in Win32 and the modular WASM page. Read the decoded actor metadata and invalid-input exit codes.

| Case | Status | Observation |
|---|---|---|
| Empty and partial manifests | pass | Zero and one actor accepted. An omitted first slot preserved the second slot ID. |
| Both slots | pass | Selection, IDs, positions, clip progress and part paths matched the expected output. |
| Invalid manifests | pass | Repeated slot, invalid clip progress, parent path, truncated part and trailing data each returned 3. |
| Rendered party | skipped | The standalone target observes metadata. Scene integration still needs a browser render run. |

## 5. Found

None after restoring the absent diagnostic entry.

## 6. Traces

- `build/squad-probe/native/Release/kr_squad_probe.exe`
- `build/squad-probe/browser/kr_squad_probe.mjs` and `kr_squad_probe.wasm`
- Fixture text files under `build/squad-probe/`

## 7. Verdict

Pass on the reader's eight authored cases in each runtime.
