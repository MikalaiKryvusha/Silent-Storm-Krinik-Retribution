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

## 4. Checks

Hygiene: Read the foreground guard, camera projection, selected tracker and saved trace fields.

Functional run: Opened the original game, sent the click in its focused client, and compared the native saves before and after the click.

| Case | Status | Observation |
|---|---|---|
| Starting state | pass | First tracker selected, cell (53, 5), 53 AP. |
| Reaching the adjacent cell | fail | The focused click left the actor in the same cell. The old probe restored the cursor before saving the final trace. |
| Hover trace before clicking | blocked | Updated capture checks the resolved cell first. Its game window did not receive focus within the operator window. |
| AP charge for observed movement | blocked | No successful move was observed. |

## 5. Found

- The initial input test needs a separate hover save to distinguish a wrong traced destination from a rejected move command.
- The repeat depends on a focused native window.

## 6. Traces

`build/native-reference-2864e2f97bbe4b23b68ec588e9e0996d/save/default/kr_move_trace_start/game.sav` and `kr_move_trace_end/game.sav` in the same capture. Retry driver: `build/native-movement-control.ps1`.

## 7. Verdict

Partial. The initial focused click and its unchanged result were observed. The hover and AP comparison remains open.
