# Native game startup and source baseline

**Created:** 2026-12-06 · **Run by:** Codex · **Build:** Reconstruction `37357c5` Win32 Release and RelWithDebInfo, installed Sentinels — Redesigned 2.26e

## 1. Work

Attempt to launch the native game on the local machine and distinguish the observable startup of the installed Sentinels from the reconstructed original-game executable. [Native runtime investigation](../../bugs/01_reconstruction_native_runtime.md)

## 2. Contour

Windows local stage. Reconstruction used `upstream/Complete` as its working data directory and `upstream/bin` for its legacy DLLs after the first launch. Sentinels used its own installed directory and executable.

## 3. Runs

| Moment | Command | Observation |
|---|---|---|
| 2026-12-06 00:44:16 +03:00 | `cmake --build Silent-Storm-Reconstruction/build --config Release` | Exit 0. Fresh Win32 `Game.exe` produced. |
| 2026-12-06 00:46:51 +03:00 | `Game.exe -windowed -nosound -harness` in `upstream/Complete` | No game window. Windows System event 26 identified missing `IMorphFile.dll` and `TriangLib.dll`. |
| 2026-12-06 00:48:28 +03:00 | `Game.exe -windowed -nosound -harness` with `upstream/bin` added to the child environment `PATH` | Loader progressed. `start.cfg` ran and the player was created. Exit `0xC0000005`. |
| 2026-12-06 00:50:57 +03:00 | `SENTINELS.EXE -windowed` in `D:/Games/Silent Storm - Sentinels - Redesigned - 2.26e` | Window titled `Silent Storm` appeared. Screen capture at 00:51:19 shows rendered game content. |
| 2026-12-06 00:53:02 +03:00 | `CloseMainWindow()` on the launched Sentinels process | The window accepted the close request and the process exited. |
| 2026-12-06 00:53:18 +03:00 | `Game.exe -windowed -nosound -harness -cfg D:/work/ai_sandbox/Silent-Storm-Krinik-Retribution/build/reconstruction-idle.cfg` with the same child `PATH` | Comment-only config executed. Exit `0xC0000005` at the same top frame, `Game +0x10726D`, reading `0x2C`. |
| 2026-12-06 00:49:05 +03:00 | `cmake --build Silent-Storm-Reconstruction/build --config RelWithDebInfo --target Game --parallel 3` | Exit 0. `Game.pdb` exists alongside that binary. |
| 2026-12-06 00:56:56 +03:00 | RelWithDebInfo `Game.exe -windowed -nosound -harness` on `upstream/Complete` | Symbolized fault in `NUI::GetFontFormatInfo`, `Main/UIML.cpp:50`. |
| 2026-12-06 00:59:55 +03:00 | RelWithDebInfo `Game.exe -windowed -nosound -harness -cfg D:/work/ai_sandbox/Silent-Storm-Krinik-Retribution/build/reconstruction-idle.cfg` in `build/reconstruction-font-probe` with `res/Fonts` | Stayed running in a game window. `quit` stopped it at 01:01:22. The first captured frame had placeholder glyph textures. |
| 2026-12-06 01:01:37 +03:00 | RelWithDebInfo `Game.exe -windowed -nosound -harness` in the same probe with `res/Textures` and `res/LRTextures` | Passed the original font crash. The staged config progressed into the menu startup and stopped with a different access violation. |
| 2026-12-06 01:02:40 +03:00 | RelWithDebInfo `Game.exe -windowed -nosound -harness` in the probe, now with `Scripts` | Common scripts loaded. A fault at shutdown contained an NVIDIA overlay frame. This stack alone does not establish the root cause. |
| 2026-12-06 01:03:21 +03:00 | RelWithDebInfo `Game.exe -windowed -nosound -harness -cfg D:/work/ai_sandbox/Silent-Storm-Krinik-Retribution/build/reconstruction-idle.cfg` in the probe | Displayed a readable `INTERMISSION` frame and cursor. `quit` stopped it at 01:04:04. |

## 4. Checks

Hygiene: built Reconstruction with Win32 Release. Checked Windows loader events, recorded fresh harness logs and inspected the registered Steam library layouts for app 254960.

Functional run: launched the installed Sentinels executable, observed a live native window and recorded a frame. Launched Reconstruction on the separately staged development assets and read its loader and startup behavior through fresh Windows events and harness logs.

| Case | Status | Observation |
|---|---|---|
| Installed Sentinels startup | pass | Native window remained responsive and rendered game content. The run did not proceed into a scenario. |
| Reconstruction startup on local development data | fail | The normal menu reaches a later failure after the font resource layout is corrected. |
| Reconstruction isolated intermission | pass | Staged loose fonts and textures produced a readable screen and rendered cursor. The process accepted `quit`. |

## 5. Found

- `IMorphFile.dll` and `TriangLib.dll` exist in `upstream/bin`. Adding that directory to the process `PATH` resolved the observed loader popup.
- Both the initial menu and the intermission control dereferenced a missing font. Staging loose font and texture directories resolved that failure. A later crash remains in the normal menu run. [Bug 01](../../bugs/01_reconstruction_native_runtime.md)

## 6. Traces

- `build/native-sentinels-menu.png` — observed native frame.
- `build/reconstruction-37357c5-complete-console.log` and `build/reconstruction-37357c5-complete-stack.log` — first observed crash after resolving legacy DLLs.
- `build/reconstruction-37357c5-symbolized-stack.log` — font dereference in the symbolized build.
- `build/native-reconstruction-rendered.png` and `build/reconstruction-37357c5-rendered-harness.log` — readable control frame and observed quit.
- `build/reconstruction-37357c5-menu-probe-stack.log` — later stop after loose fonts, textures and scripts were staged.
- `upstream/Complete/_console.log` and `_saveload.log` are rewritten on each `-harness` run. Copy them before trying another variant.

## 7. Verdict

partial — the installed Sentinels boots and renders. Reconstruction renders the isolated intermission with the staged fonts and textures, then exits on command. Its full menu remains unverified.
