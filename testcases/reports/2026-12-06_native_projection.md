# Saved mission camera projection in Win32 and Chromium

## 1. Subject

Project world coordinates through the saved tactical player's camera into WebGPU clip coordinates. The [runtime API](../../port/scene-camera-projection/mission-projection.h) outputs the forward matrix in column-major order for a WGSL uniform.

## 2. Source

The [staging tool](../../tools/stage-native-projection.mjs) retains GetForwardDir, GetCP, GetPos and GetTransform from Camera.cpp, the native Euler-to-matrix, perspective and axis-switch methods from Transform.cpp, quaternion and inverse operations from Misc/Geom.h and forward stack multiplication from Transform.h. Source revision is Reconstruction `37357c5`. The rendering adapter uses the original +Y forward axis, normalized screen rectangle, horizontal FOV in degrees, radian pose angles, near/far distances and shake offset. Native clip depth already runs from zero to w. The adapter returns only the forward transform.

## 3. Replay

`node tools/test-native-projection.mjs [before.sav after.sav]` builds a Win32 reference using the complete checkout's original Transform.cpp and Transform.h, then builds the staged adapter on Win32 and WebAssembly. `python -B tools/export-native-projection.py <save>` reads all 17 parameters from the player's actual camera using the mission and player-tracker pointer chain. On the stand the optional slot pair was `build/native-reference-4eb9e611173747efa7c2a7a4485389d3/save/default/{kr_before,kr_script}/game.sav`.

## 4. Controls

The six successful cases were the analytical +Y-forward, near/far and aspect case, Entrance baseline, post-script pose, a portrait viewport with nonzero roll/shake/screen shift, and the two real slot exports. Invalid near/far ordering was rejected. With a square-pixel 400×200 viewport, FOV 90, near 1 and far 10, (1,1,0.5) projected to (1,1,0) in NDC and (0,10,0) to far depth 1.

## 5. Real observations

Both slots carried clip distances approximately 0.1 and 100, zero shake and normalized screen rectangle (0, 0.041666668, 1, 0.776041687). Their own anchors projected to (0, 0.18229165) in NDC. At 1024×768 the recorded Fritz spawn (32.5, 2.5, 4.65625) projected to pixel (549.069, 327.395) before and outside the viewport at (3559.348, 8753.280) after the scripted camera change.

## 6. Numerical comparison

For all six inputs, all 16 Win32 adapter matrix elements matched the full native transform-stack output. Headless Chromium WASM matched each printed reference element at nine significant digits. The receipt and binaries were produced in `build/port-native-projection/run-lxbs0f/`.

## 7. Scope

This comparison covers camera numerics for the saved player camera. Choosing an alternate cinematic camera, per-frame simulation, render-target cropping and HUD compositing remain separate responsibilities. The native mission renderer supplies the normalized target rectangle for clipping/compositing in addition to this matrix.
