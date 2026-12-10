# Test run report — Native movement click

**Created:** 2026-12-10 16:56 +03:00 · **Run by:** Codex · **Build:** local Win32 Reconstruction, Entrance on pinned Complete data

## 1. Work

Measure a native move from cell (53, 5) to unlocked neighbouring cell (52, 5) and record the actual AP charge. [Plan 28](../../plans/28_epic16_2_browser_entrance.md)

## 2. Contour

Windows 11, native client viewport 1024×768, fixture Entrance and first player tracker selected. The native camera oracle projects the target to client pixel (532, 363). The control script checks foreground ownership before synthetic input.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10 16:50 | `powershell -NoProfile -File build/native-movement-control.ps1` | Input sent to the focused game. Actor stayed at (53, 5), AP remained 53. |
| 2026-12-10 16:53 | `powershell -NoProfile -File build/native-movement-control.ps1` | Native readiness receipt timed out. |
| 2026-12-10 16:54 | `powershell -NoProfile -File build/native-movement-control.ps1` | Updated hover probe waited for focus. The voice call was dispatched, the focus wait timed out, and the game exited. |
| 2026-12-10 18:12 | `powershell -NoProfile -File build/native-movement-control.ps1` | The focused game resolved pixel (532, 364) to tile (51, 5). The probe stopped before clicking because it expected (52, 5). |
| 2026-12-10 18:15 | `powershell -NoProfile -File build/native-movement-control.ps1` | The updated probe confirmed the system cursor at (643, 411), the native hover at (52, 5), and the completed step from (53, 5) with 53 AP to (52, 5) with 52 AP. Exit 0. |

## 4. Checks

Hygiene: Read the foreground guard, camera projection, selected tracker and saved trace fields. The local driver now records the Windows cursor position before the move, immediately after `SetCursorPos` and after settling. It also reads the clip rectangle.

Functional run: Opened the original game, sent the click in its focused client, and read the saved state before the click, under the cursor and after the step. The final run used the same build and fixture with a different saved camera transform.

| Case | Status | Observation |
|---|---|---|
| Starting state | pass | First tracker selected, cell (53, 5), 53 AP. |
| Hover trace before clicking | pass | Final run: the system cursor held at (643, 411) and the engine saved `tileSet=true`, `objectSet=false`, cell (52, 5). |
| Reaching the adjacent cell | pass | Final run: the actor save changed from (53, 5) to (52, 5). |
| AP charge for observed movement | pass | Final run: the actor save changed from 53 AP to 52 AP. |
| Destination guard | pass | The 18:12 run saved a hover at (51, 5) and stopped before the click. |

## 5. Found

- The 18:12 hover save resolved (51, 5) at world point (31.421, 2.622, 4.636). The cause of the earlier cursor mismatch remains unconfirmed.
- A focused native window and a verified hover are prerequisites for measuring the click.

## 6. Traces

`build/native-reference-2864e2f97bbe4b23b68ec588e9e0996d/save/default/kr_move_trace_start/game.sav` and `kr_move_trace_end/game.sav` in the same capture. Retry driver: `build/native-movement-control.ps1`.

The 18:12 repeat saved `build/native-reference-e3373b20691445779c5ea48202c8f24d/save/default/kr_move_trace_hover/game.sav`. The 18:15 run saved all three slots in `build/native-reference-91b27877be8845feba8743eeccf4fc5c/save/default/`. Read `kr_move_trace_hover/game.sav` with `python -B build/read-movement-trace.py <save>`. Read `kr_move_trace_start/game.sav` and `kr_move_trace_end/game.sav` with `python -B tools/export-native-actor.py <save> --complete upstream/Complete --stance-only`.

## 7. Verdict

Pass for the measured Win32 cardinal step. The navigation cases for diagonal steps, obstacles and longer routes remain open.
