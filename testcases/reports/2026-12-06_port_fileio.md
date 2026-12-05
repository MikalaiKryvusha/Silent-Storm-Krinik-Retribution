# Staged FileIO reader in Win32

## 1. Work

Verify [plan 13](../../plans/13_DONE_epic12_1_first_pal_module.md) against the [authored control package](../../researches/10_port_compatibility.md#native-package-fixture).

## 2. Contour

Windows local stage. MSVC 19.44, SDK 10.0.26100, CMake 3.31.6, Win32 Release. The staging tool reads the Git blobs of Reconstruction `37357c5bdd414737d0b6f7825fb3d09d4e32a42b`. The CTest driver recreates the 76-byte fixture produced by PkgBuilder from the authored 20-byte record and checks its SHA-256 before use. The driver also writes one signature variant and one payload variant.

## 3. Runs

| Moment | Command | Result |
|---|---|---|
| 2026-12-06 02:08 +03:00 | `node tools/test-port-codec.mjs` | Win32 and Chromium agreed on zlib 1.1.3, 20 bytes and CRC32 `5506aeb4`. |
| 2026-12-06 02:12 +03:00 | `node tools/test-port-fileio.mjs` | Two matching preparations. Five upstream translation units compiled and linked. CTest 4/4. |
| 2026-12-06 02:15 +03:00 | `node tools/test-port-fileio.mjs` | Final source and runner snapshot. CTest 4/4. |
| 2026-12-06 02:16 +03:00 | `node tools/test-port-fileio.mjs --stage-only` with a process-local Git `url.*.insteadOf` rewrite | Receipt SHA-256 matched the final normal run. |
| 2026-12-06 02:12 +03:00 | `node ../../../../port/fileio-probe/check.mjs ../../../port-codec-probe/native/Release/kr_codec_probe.exe fileio_record` from the native FileIO run directory | Exit 1. The driver rejected the codec output even though the codec process exited 0. |
| 2026-12-06 02:11 +03:00 | `npm run test:native` | Core CTest target passed. |
| 2026-12-06 02:11 +03:00 | `npm run build:web` and `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Browser C1–C10 and K1 passed at DPR 1 and 2. |

## 4. Checks

Hygiene: compared both staging receipts and their original and staged SHA-256 values. The named rules isolate the preambles, updater and unused object-graph teardown, normalize includes, and make dependent template names explicit.

Functional run: the standalone program opened the archive using upstream `OpenFilesPackage`, retrieved the entry using upstream `CPackageStream`, and printed the raw record bytes as hex. The driver read stdout and hashed those bytes independently.

| Case | Status | Observation |
|---|---|---|
| Record 67 | pass | 20 bytes, SHA-256 `bb6a02afe8caddb5fdd61be04b094c28ebd066644cca66accf98d440b55fab45` |
| Missing file | pass | Exit 2 and `package missing` |
| Bad signature | pass | Exit 3 and `invalid package` |
| Changed first payload byte | pass | 20 bytes, SHA-256 `f28c4c511547cadf6b91d15204a552f3664b4ec12687ad1a67ce8910061fcdab` |

## 5. Found

The independent run twice hit a 5-second first-launch timeout. Direct runs and twelve successive CTest smoke reruns succeeded. The driver now allows 30 seconds; the final run passed all four cases. The scope was the authored integer index fixture. Save objects, wide strings and general archive validation require distinct coverage.

## 6. Traces

- `build/port-fileio-probe/run-zTDqbM/sources.json` and `native/Testing/Temporary/LastTest.log` under the same run directory.
- `port/fileio-probe/check.mjs` contains the repeatable four-case driver.

## 7. Verdict

Pass for the native FileIO phase. The browser and Lua parity gate belongs to [phase 2](../../plans/21_epic12_2_wasm_bringup.md).
