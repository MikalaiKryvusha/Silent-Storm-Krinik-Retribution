# Fritz neutral head and glasses

## 1. Subject

The four skinned body submeshes omit Fritz's face and glasses. The local Win32 [baker](../../tools/bake-native-head.mjs) produces the distinct head attachments consumed by the [actor renderer](../../platform/web/actor_view.cpp).

## 2. Inputs

Complete game.db persona 54 uses ComplexHeads/14, FritzWagner. Its head record 20 uses material template 995, material 1455 and diffuse texture 2176 (alpha test). It has no hair. Its world Mesh1 is model template 3046 (SoldierGlassesFritz), model 4558, geometry 2682. Material slots 1 and 2 use parts 68218 and 133754, materials 1473 and 1471 and opaque textures 2198 and 2197. Body textures 1882 and 6761 have fully opaque base mips, 1884 has cutouts and all base-mip texels of 1885 are transparent.

## 3. Conversion

`node tools/bake-native-head.mjs build/fritz-neutral-head` uses pinned data and runtime blobs from Nival `ae92317`. The interop headers and host initialization glue come from Reconstruction `37357c5`. The converter loads the serialized segment in the native LifeStudio runtime, registers the tree.mma root, clears macro-muscles, computes physics, fills unused vertices and calls Process with stride 3. There is one 419-position segment. The exporter applies the source seam map, face triangles, UVs and neutral smoothing groups. Face geometry incorporates the engine's 0.014 scale, −π/2 yaw about Z and −0.035 Y offset. Glasses stay in their original bone-local coordinates.

## 4. Attachment

RWGame.cpp attaches the character head through CAddBoneFilter at index 12. GAnimation.cpp composes its absolute unscaled bone orientation and translation. GView.cpp applies the local conversion above to the face, while glasses use the parent placement directly. The renderer appends this bone transform to the 46 skin matrices. All three derived meshes reference this attachment with unit weight.

## 5. Checks

Two independent Win32 builds produced the following identical outputs. The shared mesh loader decoded every generated part again before the converter wrote it.

| Output | Vertices | Triangles | SHA-256 |
|---|---:|---:|---|
| face.geom | 447 | 776 | `c530826a37f5883ef06e89b316a53b6e09b2d74d4ec396ae1e3218958eda7dad` |
| glasses-frame.geom | 288 | 144 | `e8ff65566bb9053b4a4aadb1cfb06222093df25f238253f03f9c03eb4a6962f8` |
| glasses-lenses.geom | 32 | 24 | `9f619e2b288505df327e60dddcf7b3593ea1e87a0ed3ed164ccee410d61ff15c` |

A separate read checked 447 face UV pairs, every triangle's original three indices, and all 28 duplicated seam positions. The engine consumes the rest of each face index range for normal smoothing. C++ face coordinates spanned approximately 0.178 × 0.232 × 0.233 units in bone-local space.

## 6. Texture observations

GPixelFormat.h and GTexture.cpp define 4×4 DXT1 blocks and upload them to D3D. The browser decodes the base mip into RGBA8. An independent Pillow BC1 decoder matched every channel byte of all four body textures, plus an authored red/green and blue/white block containing all four selectors and transparent mode. The comparison used the C++ routine from actor_view.cpp compiled to WASM. The shader compiled and its render pipeline validated in Chromium. A browser screenshot and physics/animation comparisons belong to the integrated scene run.

## 7. Scope

The browser uses the actual neutral face shape and animated head-bone placement. Facial expression clips, lip sync, original layered lighting, and outfit equipment are separate features. DLLs stay in the local conversion tool's work directory. Its output directory carries only the locally derived meshes.
