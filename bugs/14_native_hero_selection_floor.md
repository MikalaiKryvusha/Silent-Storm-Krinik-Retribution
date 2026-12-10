# Bug 14 — Win32 hero selection shows a white grid below the lineup

**Status:** Mitigated on the Axis reference stand · **Severity:** S2 · **Build:** Reconstruction `37357c5`, Win32 RelWithDebInfo with Complete data · **Observed:** 2026-12-10 21:41 +03:00

**Accepted when:** After Campaign → Axis → Next, compare the stage in the native build with the same screen in Silent Storm 1.2. The gray pavement, wall and flags appear around the six actors.

## Observation

The before and after frames for the body package both show a bright grid and open background. See the `hero.png` captures in `build/native-campaign-alias-d32da9ea811441a68c08b5d680a5af38` and `build/native-campaign-geometry-88aa2a7542ce4eef9616e5e5db798dcb`. The archived release 1.2 screenshot shows gray pavement, the wall and three flags. [Axis hero-selection screenshot](https://i.imgur.com/SSQ0U.jpg) · [Capture account and version](https://rpgcodex.net/forums/threads/lets-play-silent-storm.76268/)

## Data and render path

- Variant 4505 has a 16×16 terrain grid with all 289 vertex samples using tile record 11. `TerrainTiles` names that record `Transparent`. Diffuse texture 10 is a white 256×256 DXT1 image. The record also references mask 1716. The capture is `build/native-hero-world-39ff3e9f251d43cebb6ba651e483b7b6/save/default/kr_hero_world/game.sav`.
- The saved world contains 17 ordinary object instances using geometry 3003 (`Wall`, source `Interface/CharScreen/Flags.mb`), material 2890 and diffuse texture 4621. Three animated decoration objects use geometry 3002. Neither geometry ID is in the 38-record hero and mission body package.
- `Main/GView.cpp` checks `CResourceFileOpener::DoesExist` before rendering ordinary or skinned parts. `Main/GResource.cpp` checks the package index for this build. A loose mesh file does not satisfy this preflight.

## Controlled run

Only IDs 3002 and 3003 were added to the 38-record control package. The resulting 40-record `Geometries.res` had SHA-256 `3faf6ca057ccb211575c7ef083baea162a5a3936fad1a6af341ae0e9500ccf6b`. The same Campaign → Axis → Next route restored the pavement, wall, flags and shadows. The visible white grid disappeared. The test process exited with code 0 on the harness `quit` command. The new frame is `build/native-campaign-geometry-241886dd3fce4ca2a330be140a2cb723/hero-restored.png`.

Use this stand as the reference for the Axis hero stage. The standard native launcher and browser hero stage still need their own integration checks.

## Links

[Body package comparison](13_native_campaign_body_parts.md) · [Plan 28 player entry](../plans/28_epic16_2_browser_entrance.md#player-entry)
