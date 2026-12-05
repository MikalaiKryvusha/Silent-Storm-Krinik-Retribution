# Research 10 — Source compatibility and the first FileIO fixture

> **Created:** 2026-12-06 · **Parent:** `plans/20_DONE_epic10_2_compare_controls.md` · **Status:** Initial phase 0 comparison complete · **Outbound:** `plans/13_epic12_1_first_pal_module.md`

The source identities come from the [pinned baseline](09_port_input_baseline.md). `git diff --stat` between imported Reconstruction `61b033f` and local `37357c5`, limited to `FileIO Script Main`, reports 184 changed files. That comparison measures updates within Reconstruction. The table separately compares the 2003 source and current reference seams.

| Area | Observed boundary and difference | First port check |
|---|---|---|
| `FileIO` and `.res` | Official Jan03 `FileIO/FilesPackage.cpp` accepts `0x95938921`. Local TanghaohanSC Jan03 mirror includes its `277e93b52` patch accepting Steam Gold `0x96948A22`. Reconstruction `FileIO/FilesPackage.cpp:5–9` accepts both and passes the index to `CStructureSaver`. Directory scanning uses Win32 `FindFirstFile`. | Start with the existing package-open and read route. Keep packing and directory scans apart from browser runtime. Exercise the authored package and distinct missing-file and invalid-header cases. [Official source](https://github.com/nival/Silent-Storm/blob/bfdd464e0565f449f2dcda3cc011dad07dc33d8c/Soft/Andy/Jan03/a5dll/FileIO/FilesPackage.cpp) |
| Lua | Jan03 and Reconstruction `Script/lua.h` declare `Lua 4.0`, `lua_open` and `lua_dostring`. `Script/Script.cpp` and `Script/lvm.cpp` changed between imported and local Reconstruction. | Pin the VM translation units. Compare the same synthetic inline expression and syntax error across native and WASM before connecting scripts that depend on the scene. |
| `NGfx` | `Main/Gfx.h:47` exposes `Init3D(HWND)` in both local source trees. Reconstruction declares `CreateBuffer` in `Main/GfxBuffers.h:142`. Android describes the GLES device implementation behind the NGfx boundary. | Separate surface creation first. Trace a buffer creation and real draw caller before selecting the browser adapter state mapping. [Pinned renderer notes](https://github.com/timskap/silent-storm-port/blob/23fec86/android/docs/RENDERER.md) |
| PAL | Reconstruction `Game/WinFrame.cpp` handles Win32 messages, `Misc/HPTimer.cpp:63–88` reads QPC and tick count, and `Main/GResource.cpp:379` starts a Win32 thread. The Android branch has a separate compatibility and staging layer. | Inventory dependencies from chosen translation units. Adapt file I/O and timing with explicit widths and paths, use an initial single-thread browser bootstrap and stage any needed source adjustments. |
| Database and saves | Reconstruction registers `CDBTableDataStorage` as `0xa1843130` in `ADOImport/BasicDB.cpp:161` and reconstructs release records during load. The official Jan03 source lacks the release storage code highlighted in the upstream issue. Android documents version-sensitive save and database layouts for its separate runtime. | Keep versioned fixtures and compare readers against pinned expected IDs. Test round trips after the native and WebAssembly modules agree on input handling. [Upstream format discussion](https://github.com/nival/Silent-Storm/issues/3) · [Android integration notes](https://github.com/timskap/silent-storm-port/blob/23fec86/android/docs/RECONSTRUCTION.md) |

## Native package fixture

At 2026-12-06 01:42:15 +03:00 the actual Reconstruction `build/Release/PkgBuilder.exe` packed an authored ASCII file named `67`, content `KRINIK-PORT-PROBE-V1` without newline. Two invocations of `PkgBuilder.exe build/port-fileio-baseline/probe.res build/port-fileio-baseline/input` exited 0 with identical archive SHA-256. The baseline uses generated inputs under ignored `build/`.

| Item | Expected observation |
|---|---|
| File entry | ID `67`, 20 bytes, SHA-256 `bb6a02afe8caddb5fdd61be04b094c28ebd066644cca66accf98d440b55fab45` |
| Package | Signature `0x95938921`, index offset 28, length 76, SHA-256 `e5361fcdd1040e61468158379bbe5edf5465e9940ae32ee6eec58b2576ea1425` |

This establishes a source-built reference artifact. The reader's ID, payload length and checksum still need observation through the selected native and browser module targets. The Windows startup control and Android stand availability remain as recorded in `researches/09_port_input_baseline.md`. The standard menu/gameplay baseline awaits compatible data.
