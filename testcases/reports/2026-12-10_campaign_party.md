# New campaign party in Chromium

## Stand and input

Reconstruction `37357c5`, Complete game.db, Chromium with WebGPU NVIDIA. The Win32 campaign was started through the menu on Normal with Axis preset 108. The local reference directory is `build/native-campaign-geometry-993edb41b36b49ecaad76ef521fc2ff9/save/default/kr_campaign_control/`.

## Expected

The local scenario player starts with the selected mercenary. Enemy groups retain their saved membership. The Axis target for initial deployment uses the same grid cell as the native restart.

## Run and observations

`python -B tools/inspect-campaign-save.py <save>` follows the active mission to its global game, current zone and player mercenaries. `node tests/browser_mvp.mjs --intro` opens the menu, selects the side and hero, and starts the authored mission scripts in Chromium.

| Input | Observation |
|---|---|
| Win32 Axis restart and dialogue saves | Map 3, difficulty 1, zone 123, template 3689, variant 6213, side 1, mercenaries [108]. The restart's world player 0 has one unit at (2, 13). |
| Console-map snapshot shipped as the Axis terrain | Map 0, null zone, template −1, mercenaries [54, 53, 14]. Its UnitHero waypoint points to (2, 13). |
| Chromium, Allies default male | One local mercenary, 178. The world provides UnitHero at (13, 13) and group 123 has three members. |
| Chromium, Axis default male | One local mercenary, 108. Group 125 has three members and player 2 has four. |
| Chromium, Axis second nationality, female | One local mercenary, 167. An added Lua assertion in this control verifies the first member is the hero and the second member is nil. The other two cases run the unmodified mission scripts. |

## Limits

These observations cover the party exposed to Lua and the map's deployment waypoint. Placement in the path network, a live current zone, the visible hero and the first dialogue require further porting. The frozen-start helper in Versions/Current returns from `WaitForUI` before polling the interface command. The earlier helper in Complete polls the command during the freeze.
