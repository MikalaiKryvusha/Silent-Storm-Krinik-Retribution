# Tactical camera input in Chromium

## Stand and acceptance

Reconstruction `37357c5`, Axis normal campaign through the menu, mission 6213. Compare mouse and keyboard actions with `Complete/cfg/input.cfg`. Confirm that panning moves the image while preserving orientation and scale. Source, limits and map rectangle come from the original camera and the Win32 save.

## Runs

- `KR_BROWSER_HEADED=1 node tests/browser_mvp.mjs --intro` exercised right drag, middle drag, Ctrl + right drag, wheel, arrows (tap and hold), Ctrl + arrows, Page Up, and edge scrolling. The pan controls gave the same GPU projection matrix, changing only its translation column. The reverse drag restored the anchor. Releasing a held key or moving away from the border stopped movement.
- `KR_BROWSER_HEADED=1 node tests/browser_mvp.mjs --entrance` exercised the overview camera, original mission view, wheel and one- and two-finger gestures. The mission still drew 224 scenery instances.
- `node tools/test-native-projection.mjs` compared all 16 matrix elements with the original Win32 projection for four camera configurations, then ran the same cases in Chromium.

The Axis camera clamps the anchor to x = 1.875…33.125, y = 1.875…28.125. The current port uses the original view directions, zoom-dependent input gain and soft-limit calculation. Cinematic movement, the native terrain/floor clearance and the original interpolation of the live pose remain separate work.

Владелец опробовал управление в видимой браузерной сборке 10 декабря и отметил: «оо, теперь камера похожа на оригинальную ванильную». Локальные кадры — `build/live-axis-controls-intro.png` и `build/live-axis-controls-pan.png`.
