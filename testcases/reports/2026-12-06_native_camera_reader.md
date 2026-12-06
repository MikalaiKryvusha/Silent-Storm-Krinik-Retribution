# Native player-camera observation

## 1. Work

Read the live player camera saved by the Windows mission in plan 17. The observer follows the interface stack to the mission, active player tracker and camera. Each link must match its expected class. [Reader](../../tools/read-native-camera.py)

## 2. Contour

Local Win32 Reconstruction `37357c5` snapshots and Python 3.14. A separate local MSVC build used the pinned staged FileIO implementation of `CNetCompressor::Unpack` as the decoding reference. Fixtures and generated save bytes stayed under `build/`.

## 3. Runs

- `python port/scene-camera/test_camera.py -v` passed four tests. Controlled inputs distinguish player and cinematic cameras, retain different signed coordinates, exercise both accepted slot magics and reject missing links, wrong classes, duplicate fields, nonfinite placement, truncation and invalid packed payloads.
- `python tools/read-native-camera.py build/native-reference-2745a584f4854158a19e5b1168122e01/temp/restart.sav` reported anchor (0, 0, 0), rod 25, pitch and yaw −1.134464, roll 0, FOV 35.
- `python tools/read-native-camera.py build/native-reference-f6a0729e389447b2b90fa9dd5f01c3ff/save/default/kr_before/game.sav` reported the same orientation and anchor (2, 54, 0).

## 4. Checks

The local Win32 decoder and observer produced byte-identical object tables, root data and object bodies in two retained raw snapshots. In the first, the three decompressed lengths were 175797, 1292 and 1876369 bytes. A match can refer to the zero immediately before the first byte in the compressor's seeded ring. Layout and packing sources are `FileIO/BasicChunk1.cpp`, `FileIO/Cruncher.cpp` and `FileIO/Streams.h`.

## 5. Found

The frame rendered during an ordinary player turn uses the active player's camera. The mission also retains a cinematic camera. The observer always reports the player's serialized camera, including in saves from other contexts where the rendered camera may differ. The placement contains anchor XYZ, rod, pitch, yaw, roll and FOV. [Scene manifest](../../researches/13_native_scene_entry.md#default-mission-on-the-complete-dataset)

## 6. Traces

Raw input digests (SHA-256) were `150a02cd6978ff5a5fe92748802fdb3ba46e2d0e14fc6628bedf02fb6182fb29` and `e2785f245cc1a2ca335dec67579ee59836cc8b194173bae85fb3a377742811b2`. The named slot digest was `45ceeab6ef8f0f7a966771ecfa3b48799f47f4f03a8cdcc2f3404acf288cc14f`. An early restart carried a very large finite X; its native payload matched the independent decoder. Comparisons of camera movement require before/after saves from one process and an idle control.

## 7. Verdict

The reader recovered player-camera placement from local raw and named saves and passed the independent decode comparison. Measuring the change caused by camera input requires a separate mission replay.
