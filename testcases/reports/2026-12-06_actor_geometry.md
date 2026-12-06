# Fritz body geometry in Win32 and Chromium

## 1. Subject

The [loader](../../port/actor-geometry/actor-geometry.h) decodes a skinned model material part from the pinned Complete dataset. The [native scene manifest](../../researches/13_native_scene_entry.md) identifies Fritz's geometry 1793, skeleton 8 and four material slots. The head and equipment may have separate render paths.

## 2. Source

The model part ID is the geometry ID plus the material slot shifted left by 16 bits (Main/GResource.cpp). Main/GView.cpp pairs each part with its material, fetches inverse binds by geometry ID and uses the model's own skeleton. The [stage](../../tools/stage-actor-geometry.mjs) pins Reconstruction `37357c5` and retains FileIO, the original raw layouts, ConvertWeights and SPolygonIndices::GetTriangles. The archive inputs are four Git blobs in Nival revision `ae92317`. The test verifies their full digests before each build.

## 3. Execution

`node tools/test-actor-geometry.mjs` builds an x86 Release executable and a WASM module. It runs both on the same four game records, an independently constructed quad and six invalid inputs. Receipts for the observed run live under `build/port-fileio-probe/run-DeYWrr/` in sources.json and actor-sources.json. Each platform passed eleven cases.

## 4. Geometry observations

| Slot | Native resource | Vertices | Triangles | Material | Diffuse texture |
|---|---:|---:|---:|---:|---:|
| 0 | 1793 | 232 | 284 | 1273 | 1882 |
| 1 | 67329 | 576 | 244 | 4688 | 6761 |
| 2 | 132865 | 462 | 636 | 1277 | 1884 |
| 3 | 198401 | 53 | 53 | 1279 | 1885 |

Coordinates are model-local positions in the native bind pose, with Z up. The combined bounds are approximately X [−0.873776, 0.873886], Y [−0.194328, 0.167091] and Z [−0.000000001, 1.679711]. The loader copies source UVs directly and exposes source float normals before retail compact-normal quantization. It preserves the native influence order and values without normalization. Bone indices address Binds/1793 (46 matrices). Rendering an animated actor requires applying those matrices with the sampled skeleton pose, then placing the actor in the world.

## 5. Verification

The test hashes the entire exported mesh in vertex order using little-endian position XYZ, normal XYZ, UV, four weight floats and four bone bytes, then all triangle indices as uint16. A separate direct unpack of the Nival records produced the four full digests embedded in the runner. Win32 and Chromium matched each digest. The authored quad checks polygon fan winding and distinct bone weights whose sum differs from one.

## 6. Failure cases

Invalid vertex indices, inconsistent polygon end offsets, out-of-range bones, missing vertex groups in the influence list, nonfinite positions and truncated chunk framing produced exit 3 in both runtimes. The probe verifies preservation of the previous result on failure.

## 7. Scope

This evidence establishes decoding of the four body parts, their skin influences and triangle lists. Material sampling, animation, lighting and placement require separate rendering checks. Packed retail geometry and geometry without skin weights are outside the loader's Jan03 input contract.
