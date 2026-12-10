# Test run report — Normal Win32 startup with the menu resource directory

**Created:** 2026-12-10 18:31 +03:00 · **Run by:** Codex · **Build:** Reconstruction `37357c5`, Win32 RelWithDebInfo

## 1. Work

Follow the engine's normal startup and compare the earlier resource layout against the same layout with `res/Effects` available. [Plan 28 player entry](../../plans/28_epic16_2_browser_entrance.md#player-entry) · [Earlier startup defect](../../bugs/01_reconstruction_native_runtime.md)

## 2. Contour

Windows local runtime, windowed, sound disabled. Each run had a fresh working directory with `cfg`, `start.cfg`, a local copy of `game.db`, and the staged `res` and `Scripts` directories. The process `PATH` included `upstream/bin`. The English database was from Complete and the Russian database was from the local GOG Gold installation. Resource files were from the staged Complete data in both cases. The two success runs also mounted `upstream/Complete/Effects` as `res/Effects`.

## 3. Runs

| Moment (+03:00) | Command and input | Observed outcome |
|---|---|---|
| 2026-12-10 18:29:03 | `Game.exe -windowed -nosound -harness`, Complete DB and previous resource layout | `start.cfg` executed. Process exited with `0xC0000374`. |
| 2026-12-10 18:29:22 | `Game.exe -windowed -nosound -harness`, GOG DB and previous resource layout | `start.cfg` executed. Process exited with `0xC0000005`. The stack reaches `CParticlesLoader::RecalcValue` from `CMainMenuInterface::Step`. |
| 2026-12-10 18:30:11 | `Game.exe -windowed -nosound -harness`, GOG DB with `res/Effects` | Window handle observed after nine seconds. Harness `quit` returned exit code `0`. |
| 2026-12-10 18:30:53 | `Game.exe -windowed -nosound -harness`, Complete DB with `res/Effects` | Window handle observed after nine seconds. Harness `quit` returned exit code `0`. |

## 4. Checks

Hygiene: Read the source startup path and compared the staged database SHA-256 with the Complete and GOG sources.

Functional run: Launched Reconstruction through its default `start.cfg`. Read both console logs, the native window handle and exit result. The success runs followed the normal menu path and consumed the harness exit command.

| Case | Status | Observation |
|---|---|---|
| English and Russian DBs with `res/Effects` | pass | Each process owned a native window and stopped on `quit` with exit code 0. |
| Resource-layout control | pass | Both earlier layouts stopped during menu startup. The GOG run produced a symbolized stack. |
| Menu interaction and campaign creation | skipped | The run measured startup and shutdown. |

## 5. Found

- The earlier resource layout did not provide `res/Effects`. Adding it changed the startup outcome on both database variants.
- The GOG failure stack reached the particle loader from the main menu's drawing loop. The Complete failure returned a heap-corruption status without a symbolized exception stack.

## 6. Traces

The `_console.log` and `_saveload.log` pairs are in `build/native-startup-0cf2f3d2cd934ad4a0def0a6f8d0a67c`, `build/native-startup-6186f7a5135d4252ae32b863e4854199`, `build/native-startup-47b25dd716664cb5a38e0999e85eeb5c`, and `build/native-startup-ace3d8996bc64a88829373da33a74153` in run order.

## 7. Verdict

Partial. Both data variants with the completed resource layout reached a live window and exited cleanly. The campaign path remains open.
