# Plan 20 — Compare pinned engine sources and control runs

> **Created:** 2026-12-06 · **Parent:** `plans/10_EPIC_port_baseline.md` phase 2 · **Status:** Initial comparison verified · **Outbound:** baseline compatibility matrix

## Goal and acceptance

Complete the specification's phase 0 compatibility map before porting a module. Parent anchor: “Подтвердить контрольные сборки и карту совместимости.”

- For `FileIO`, Lua 4.0, `NGfx`, PAL dependencies and data/save formats, the matrix shall name corresponding Jan03 and Reconstruction files and classify each boundary as shared, changed or awaiting runtime evidence.
- Each control shall list the pinned revision, build command, exact input identity and observed result. The Win32 intermission and the ordinary menu shall appear as separate rows. Local Android device/toolchain availability shall be recorded independently of upstream reports.
- The matrix shall identify the first technical unit to stage, its dependency closure to inspect, and the same valid, malformed and absent-input fixtures for native and WASM. Use an authored compatible fixture for committed tests.

## Steps and observation

- [x] Compare the `FileIO`, `Script`, `Main` and graphics input surfaces across the pinned source trees. Record exact file paths and evidence. Use `git -C Silent-Storm-Reconstruction diff --stat 61b033f25a299389a648c0f84dc0f8140a6c7ef7..37357c5bdd414737d0b6f7825fb3d09d4e32a42b -- FileIO Script Main` to separate updates to the imported Reconstruction tree from differences against Jan03 itself.
- [x] Record native control command and data IDs from the [pinned baseline](../researches/09_port_input_baseline.md). Try available documented controls on compatible data. Retain the Android build prerequisites and earlier result. Mark each unverified runtime claim with the specific needed input or environment.
- [x] Prioritize the first native read path by its dependency closure. Record the chosen entry point and expected ID/size/hash observations for [plan 13](13_DONE_epic12_1_first_pal_module.md). Write the compatibility matrix and judge the phase against the specification before reporting a phase transition.

## Decisions made without the owner

- `[AI]` Use a synthetic file with numeric record ID 67 to establish a package built by the existing Reconstruction tool. Keep the fixture in the ignored build directory and record its hash and exact input.

## Status

Initial compatibility map and package baseline recorded. Windows diagnostic control observed. Ordinary menu and local Android runtime remain open on the recorded inputs. [Compatibility and fixture](../researches/10_port_compatibility.md)
