# Bug 15 — vertical mouse drag left the campaign camera still

**Severity:** S2. Reported by the owner on 10 December during a visible Chromium run.

## Reproduction and cause

Start the Axis campaign through the menu. Hold the right mouse button over the world and move vertically. The canvas screenshot stayed identical. The listener accepted only the left button and forwarded only `movementX`. The tactical projection kept its original pitch and the overview projection used a fixed elevation.

## Fix and verification

The horizontal and vertical mouse axes now reach the active camera. Right drag follows the mouse binding in `Complete/cfg/input.cfg`; the browser's existing left drag supports both axes. Pitch stays inside the hard limits read from both native intro camera records (−1.5 to −0.1 radians).

Before the fix, the headed `--intro` run failed at `vertical right drag must change the rendered view`. After rebuilding WASM, a visible Chromium run changed the canvas pixels for vertical right and left drags. A reverse drag restored the original frame for both buttons. Motion with both buttons up preserved the view. The headed `--entrance` regression passed with 224 scenery instances. Local evidence is in `build/mouse-pitch-before.log`, `build/mouse-pitch-after.log`, `build/mouse-pitch-entrance.log` and `build/live-axis-pitch-tilted.png`.
