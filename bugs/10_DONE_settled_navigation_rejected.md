# Bug 10 — Navigation exporter rejects settled saves

**Build:** `b4ab8d1` before the navigation fix.

**Environment:** Windows 11, pinned Complete and a named local Entrance save.

**Evidence:** The native navigation run report and the failing CLI diagnostic.

**Severity:** S2

## Description

The navigation exporter identified a settled saved unit as moving and refused to emit its grid.

## Steps to reproduce

1. Run `python -B tools/export-native-movement.py build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav build/nav-current-49d0aee --complete upstream/Complete` with a fresh output directory.
2. Read the process exit and the emitted files.

## Expected result

The exporter writes the grid, transform and locks for a stationary standing or crouching unit. A save containing an active executor is rejected.

## Actual result

The baseline exited 1 with `expected an integral, stationary unencumbered standing or crouching unit`. The persisted path-place moving bit was set while the unit executor and commands were empty. The old code also expected a bare integer in a field that stores a nested database reference.

## Status · DONE · 2026-12-10

The exporter checks the saved executor and commands, reads the nested reference and validates the original lock and readiness conditions. It now writes a 59 by 123 grid from both measured saves.

Hygiene: An active-executor control and a truncated-input control were rejected.

Functional run: Replayed the exporter on a fresh native save and read the header, world transform and confirmed lock counts. [Run report](../testcases/reports/2026-12-10_native_navigation.md)
