# Stationary standing and crouching in Entrance

## 1. Work

Reproduce the Windows unit's stationary stance cost, affordability and AP spending using original Reconstruction functions compiled into a Win32 and Chromium WASM probe. [Adapter](../../port/stance/stance.h) · [Test runner](../../tools/test-stance.mjs)

## 2. Source

Reconstruction `37357c5`, Complete `ae92317`. The stage retains the stance branch of `CUnitMission::GetActionAP`, the complete `CanSpendAP` and `SpendAP` methods on the RPG unit and world-unit wrapper, skill cell conversion and subtraction, and the original pose, action, perk and cheat constants. `wMainMoves.cpp:41` maps the destination pose onto an RPG action. The exposed interface handles standing and crouching on the current cell.

Complete/game.db (SHA-256 `4fba80928fb654c693d845376b79ff649f8b4b6edaeac8b82db7d38de6ef828c`) has 13 rows in RPGAPs table 0x7e, IDs 1–13. The requested record 21 is absent. The native lookup falls back to coefficient zero, then a changed stance costs at least one AP. Perk 7 has Param1 = 1.0 in RPGPerks table 101. Fritz's saved tree contained the perk with its taken flag clear. The reader records both facts independently.

## 3. Runs

The local native harness selected Entrance variant 3845 and the first player-group member, Fritz. `UnitSetSkill(u,10,0)` initialized the zero-AP control. Each `UnitSetPose` used `WaitForUnit` and a Lua receipt, then a separate named game save. In the turn-based case `WantTurnBased(1)` was followed by waiting until `IsRealTime()` cleared.

| Native mode | Initial pose/AP | Input | Observed final pose/AP |
|---|---|---|---|
| Turn-based | stand / 0 | crouch | stand / 0 |
| Turn-based | stand / 53 | crouch | crouch / 52 |
| Turn-based | crouch / 52 | crouch | crouch / 52 |
| Turn-based | crouch / 52 | stand | stand / 51 |
| Real time | stand / 0 | crouch | crouch / 0 |

## 4. Checks

`node tools/test-stance.mjs` runs authored controls, including a nonzero cost with fractional perk reduction, both AP-bypassing cheat flags, frozen-to-max versus raw skill values and invalid input. For native comparisons pass `--complete upstream/Complete` and repeat `--pair before/game.sav after/game.sav crouch|stand changed|rejected|unchanged`. All five table rows passed independently in the Win32 executable and Chromium with the WASM artifact served. The before/after inputs retain the same grid cell, actor and cost inputs.

## 5. Found

`wTurnBased.h:683–690` resolves real time from the player on top of the interrupt stack; an empty stack or ownerless top is real time. An Entrance save with turn number zero still had an owned interrupt and paid AP. The `--stance-only` export path reads this graph without requiring a supported rendering clip; the return-to-standing slot used a different animation than the two previously sampled body clips.

## 6. Traces

`build/authored-map-3845-616b0f57aaaa48bc8c29be6910aa8003/save/default` contains the turn-based slots `kr_full`, `kr_low`, `kr_rejected`, `kr_paid`, `kr_repeat`, `kr_stand`. The published checks used low→rejected, full→paid (the command first restored the test cell to 53), paid→repeat and repeat→stand. The real-time pair is low→rejected in `build/authored-map-3845-13e3924f74fd43b0a395fd27e162f342/save/default`; that filename is a test label, and the actor's pose shows the zero-AP action succeeded. The local staged receipt is under `build/port-stance/run-Xtz0b1`. No save bytes are shipped.

## 7. Verdict

The portable stationary stance decision and AP values matched the recorded game cases. Movement planning, player command ownership, execution queues, deferred animation and other tactical actions require their own state and checks.
