# Plan 11 — Pin sources and witness control environments

> **Created:** 2026-12-06 · **Parent:** `plans/10_EPIC_port_baseline.md` phase 1 · **Status:** Completed 2026-12-06 · **Outbound:** `researches/09_port_input_baseline.md`

## Goal and acceptance

Record an executable baseline for specification phase 0. Success is a local matrix with the full source identities and replayable control commands. Parent anchor: “Закрепить происхождение и зафиксировать стенды.”

- Each pinned baseline row shall include repository URL, full SHA, role in the port, whether its run was observed locally, and an evidence link. Validate local SHA and remote head independently.
- The Windows diagnostic command shall exercise Reconstruction and read a window frame or a named runtime failure. The matrix shall identify the available data directory and existing control receipt.
- The Android row shall include the active Jan03 runtime path and the separate imported Reconstruction commit. `adb devices -l` shall record device availability. SDK and NDK paths shall come from installed tooling or be recorded as unavailable.

## Steps and observation

- [x] Record refs and local status. Run `git ls-remote --symref https://github.com/timskap/silent-storm-port.git HEAD`, `git -C Silent-Storm-Reconstruction rev-parse HEAD`, and read both local `origin` URLs. Confirm the imported SHA in the pinned Android [integration notes](https://github.com/timskap/silent-storm-port/blob/23fec86/android/docs/RECONSTRUCTION.md).
- [x] Record toolchain and data readiness. Run `npm run doctor` and `adb devices -l`. Inventory the installed Android toolchain and reference data identifiers without copying game content into the root repository.
- [x] Rebuild and replay the documented Win32 control if its inputs are available. Run `cmake --build Silent-Storm-Reconstruction/build --config Release` using the house-rules CMake path. Launch the native harness with the isolated resource layout from the [native report](../testcases/reports/2026-12-06_native_source_baseline.md). Read the established frame receipt, fresh logs and the `quit` result.
- [x] Write `researches/09_port_input_baseline.md` with the exact source IDs, commands, observed outcomes, and remaining differences. Review for accidental equivalence between Android documentation, the local prototype and engine runtime.

The diagnostic `INTERMISSION` establishes startup and rendering. The gameplay and main-menu baseline is accepted only from a separate run on compatible data. Leave its exact missing input in the baseline matrix where the probe cannot proceed.

## Decisions made without the owner

- `[AI]` Repeat the Win32 harness quietly and retain the established frame receipt. This avoids screenshot conflicts on the shared desktop.
- `[AI]` Record Android repository and tool readiness without acquiring a new toolchain or using another device.

## Status

Pinned source, runtime and data receipt recorded. [Baseline](../researches/09_port_input_baseline.md)
