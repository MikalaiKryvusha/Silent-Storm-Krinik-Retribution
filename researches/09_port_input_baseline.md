# Research 09 — Pinned source and control baseline

> **Created:** 2026-12-06 · **Parent:** `plans/11_DONE_epic10_1_pin_sources.md` · **Status:** Controls recorded 2026-12-06 01:38 +03:00 · **Outbound:** `plans/20_epic10_2_compare_controls.md`

## Sources

| Source | Full SHA | Verification and role |
|---|---|---|
| [Nival main](https://github.com/nival/Silent-Storm) | `bfdd464e0565f449f2dcda3cc011dad07dc33d8c` | `git ls-remote --symref` returned `refs/heads/main` at 01:37. Publication reference. |
| `upstream/`, [TanghaohanSC mirror](https://github.com/TanghaohanSC/Silent-Storm) | `ae9231708a0c5e375c67e3bd4615c59fe113cb11` | Local Jan03 files and `Complete` test staging. |
| [timskap android-port](https://github.com/timskap/silent-storm-port/tree/android-port) | `23fec864600308b52bb3037353bcd64f86f37140` | `git ls-remote --symref` returned `refs/heads/android-port` at 01:37. Read the Android staging rules and NGfx reference here. |
| [Imported Reconstruction](https://github.com/met-nikita/Silent-Storm-Reconstruction/commit/61b033f25a299389a648c0f84dc0f8140a6c7ef7) | `61b033f25a299389a648c0f84dc0f8140a6c7ef7` | Imported in timskap. The Android build still stages Jan03. [Pinned integration notes](https://github.com/timskap/silent-storm-port/blob/23fec86/android/docs/RECONSTRUCTION.md) |
| `Silent-Storm-Reconstruction/`, [met-nikita develop](https://github.com/met-nikita/Silent-Storm-Reconstruction) | `37357c5bdd414737d0b6f7825fb3d09d4e32a42b` | `git rev-parse HEAD` matched the diagnostic Win32 build. The Android-imported revision is an ancestor, 234 commits earlier. |
| `silent-storm-port/`, [TanghaohanSC port](https://github.com/TanghaohanSC/silent-storm-port) | `57b49ef544d21385221bf54f27d001ba56b74c73` | Separate SDL3/bgfx origin. Prior native runtime remains open. [Bug 02](../bugs/02_port_native_runtime.md) |

## Controls

- **Win32:** `cmake --build Silent-Storm-Reconstruction/build --config Release` exited 0 at 01:38:14. At 01:38:32 `Game.exe -windowed -nosound -harness -cfg <absolute build/reconstruction-idle.cfg>` ran from `build/reconstruction-font-probe` with `upstream/bin` in the process `PATH`. The harness wrote `BOOT harness (no auto-load)` and `[harness] cmd: quit`, then exited 0. [Previously witnessed frame and layout](../testcases/reports/2026-12-06_native_source_baseline.md)
- **Control inputs:** `game.db` under the probe and `upstream/Complete/game.db` share SHA-256 `4fba80928fb654c693d845376b79ff649f8b4b6edaeac8b82db7d38de6ef828c`. The control config is `366c239d80a603aacf57160b1a0951c814f7d04d2f45fdb8ccb4028594a351f1`. The previously observed readable frame at `build/native-reconstruction-rendered.png` is `36c419e7107f402e68f10776eb6459b5ab525858c8af482a006fa4c9163bdebc`.
- **Android:** `adb devices -l` at 01:37:45 returned no devices. ADB was present in `C:/adb`; the SDK and NDK were not found in the environment variables and standard and project locations checked. Upstream device observations remain documentary. The local run status is blocked on an Android build environment and stand.
- **Krinik:** `npm run doctor` at 01:37:46 reported `all tools OK`. Existing browser C1–C10 and K1 remain available as platform regression checks. [Browser report](../testcases/reports/2026-12-06_tactical_paths.md)

The recorded Reconstruction control establishes loader and diagnostic rendering on the available staged assets. Normal menu and gameplay on validated original-game data remain open. No original-game packages enter the root repository through this baseline.
