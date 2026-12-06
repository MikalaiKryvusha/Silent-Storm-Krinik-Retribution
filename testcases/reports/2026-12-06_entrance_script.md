# Entrance startup in the pinned Lua VM

## 1. Work

Execute the actual Entrance mission script at top level, then dispatch its `OnEnterZone` hook. Compare the campaign string variables and the two named game objects with a saved Win32 mission.

## 2. Inputs

In the native save (SHA-256 `482d6c331c91ba0bf85b6658834c54e828e63b169dc8a265aac3d6429aeb6d67`), the active mission's derived tag 3 is variant 3845. The exporter checks the resolved local `Complete/game.db` against the Git LFS pointer at Nival revision `ae9231708a0c5e375c67e3bd4615c59fe113cb11`. Variant table 5 maps 3845 to template 2292 and ScriptID 60. The Scripts table (0xe000000c) stores CodeText as wide text. This row consists of ASCII characters and CRLF line breaks; the exported `entrance.lua` is 1,493 bytes, SHA-256 `47d4e7e151f4be18a5518d4e6f61d93de67e05bc7ecdfaad5e1b1c5192c49877`.

The export follows the mission's world, the world's tag 43 name map and each named object's RPG reference. PLATFORM is a CObjectServer (0x11291180) and SW is a CWindowDoor (0x12512140). Both refer to an NRPG::CObject (0x02781180). The independently observed post-start campaign variables come from CWorld tag 34 → CGlobalGame tag 14.

## 3. Run

`node tools/test-scene-script.mjs --native-save <path-to-Entrance-game.sav>` exports the two local files into a fresh build directory, prepares the source twice, builds Win32 and Emscripten executables, and invokes both. Chromium runs the WASM through a fresh browser module instance for each case. The retry case performs two VM entries in one instance.

## 4. Checks

| Case | Observed on Win32 and Chromium |
|---|---|
| Startup from empty campaign variables and saved named objects | Two calls to ObjectSetDestroyStage. PlatformPlace and ETStoreState both became the string `0`. PLATFORM remained at stage 0/4 with 1949/1949 HP. SW remained at 0/1 with 14/14 HP. These results match the native save. |
| Existing PlatformPlace and an unrelated key | The original top-level assignments reset PlatformPlace; the unrelated key survived. |
| Same-stage HP refresh | Starting with 1 and 3 HP, the engine's retained RPG setter restored the two actual max HP values. |
| Return from bunker flag | The actual hook entered its PlaySound branch. The adapter reported the unsupported audio effect and discarded all pending changes. |
| Object stage transition | The adapter rejected the requested stage change before its missing world/audio effects. Input state remained intact. |
| Wrong named-object class | Rejected before Lua execution, preserving the input state. |
| Retry after rejecting audio | A fresh Lua state in the same process produced the expected initial result. |

## 5. Implementation

The same static Lua 4.0 VM backs the existing probe and the scene runtime. Script registration uses real Lua C functions and tagged engine object references. The port stages CGlobalGame's original string-store accessors and CObject's original SetDestroyStage implementation. It runs queued top-level code before starting the named hook, matching the native startup order. The caller receives a result only when both phases succeed.

## 6. Traces

`build/port-lua-probe/run-dMSlVi/sources.json` records the VM inputs. `scene-script-sources.json` in the same directory records the selected gameplay definitions and adapters. The local `script/script.json` records the observed source and object identities. The build obtains game code and data from the local pinned checkout.

## 7. Scope

This is the initial zone-entry path for the verified script. The VM ends after startup and returns the resulting campaign and object data. The run does not exercise lift interaction, dialogue, deployment, audio, combat AI or a later zone transition. A saved mission supplies a post-start observation; its object values also provide the replay inputs. The independent empty-variable and altered-HP controls verify that the script and setters produce the reported changes.
