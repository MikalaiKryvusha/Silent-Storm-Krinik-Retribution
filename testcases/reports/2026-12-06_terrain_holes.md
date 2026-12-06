# Entrance terrain cutouts in Win32 and Chromium

## 1. Work

Construct the walkable-heightfield drawing surface around the two invisible floor cutouts in Entrance (mission variant 3845), preserving the original sub-cell boundaries.

## 2. Inputs

The local native mission save has SHA-256 `482d6c331c91ba0bf85b6658834c54e828e63b169dc8a265aac3d6429aeb6d67`. Its active world carries 56×120 terrain cells and two invisible contours at height offset −200. They have 64 and 16 vertices. The saved terrain groups provide a separate reference. Following mission → world → terrain → region → group → CPartBuilder yields 103 visible ground parts across 105 group entries. It yields the already clipped polygon loops used as native tessellation inputs.

## 3. Run

Run `node tools/test-terrain-holes.mjs --native-save <path-to-Entrance-game.sav>`. The runner builds Win32 Release and Emscripten binaries, exports the input grids and the native reference from the save, and runs each case again in Chromium. With no save argument it exercises authored controls.

## 4. Checks

| Case | Win32 and Chromium |
|---|---|
| Authored fractional 3×3 cutout and fully open 8×8 group | Triangle area 6,647 cells²; group (1,1) empty |
| Visible floor or overlapping rectangles | Rejected with previous output intact |
| Entrance | 105 group records, 13,058 triangles, triangle footprint 6,464 cells². Groups (3,10) and (3,11) are fully open. |

For Entrance the checks compare all clipped loops to the native producer at the original 1/4096-cell coordinate precision, preserving winding and allowing a different first point. Per-group triangle area matches signed native loop area within 0.000001 cells². A separate integer separating-axis check verifies that no positive-area triangle intrudes into either opening. The probe checks vertex heights against independent bilinear interpolation and checks UVs against each group's bounds.

## 5. Implementation

Reconstruction `37357c5` supplies the polygon Boolean operations from `Main/PolyUtils.cpp`, the clip-grid point and edge rings from `Misc/Ring.h`, the per-cell intersections, bilinear height interpolation and ear clipping from `Main/wTerrain.cpp`, and the position weld and face remap from `Main/GGeometry.cpp`. The stage replaces desktop preambles and uses nearest-even rounding for the x87 conversion. The geometry API returns the same indexed vertex format as the terrain mesh. It bounds unmerged index counts before passing them to the engine's 16-bit triangle constructor.

## 6. Traces

`build/port-terrainMesh-probe/run-fGxxgQ/holes-sources.json` records the twice-checked staging manifest. `groups.json` and `export/terrain.json` under that run directory hold the independently exported reference loops and input contours. The clipping path compiles directly from the pinned source.

## 7. Scope

The implemented contour class covers separated invisible rectangles, including the subdivided fractional boundaries in Entrance. The result is the upper terrain surface. The original engine builds vertical faces and world-edge walls through different builders. Those surfaces, their textures and their projected normals require their own checks. The saved game retains tessellation inputs and does not serialize the cached triangle arrays; exact native loop geometry and independent coverage checks establish the footprint.
