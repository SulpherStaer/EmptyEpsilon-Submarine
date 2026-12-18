# Next steps

What is still to do. Decisions are in `DESIGN.md`; how things work is in the guides and the README.

## Waiting for Carlo

- **Sounds:** all `creature-*.wav` and `hull-pulse.wav` are placeholders; a file with the same name replaces one.
- **Sound licence:** confirm where `sonar-ping.wav` and `passive-ping.wav` come from (`resources/sfx/customFrontier/License.txt`).
- **Balance:** ramming, hunting range, mines, visits and the kraken are first guesses. The constants are at the top of `scripts/creatures.lua` and in `src/spaceObjects/mine.h`.
- **Enemy sub in the GM's Create list:** it only offers subs for a crew. A computer-steered one needs a scenario line (`CpuShip():setTemplate("Test Sub")`), as in scenario 92.
- **Evil Aquila / Eos island:** dropped for now; placing a base is enough.

## Open

- **AI subs fire at targets behind rock**, so they waste torpedoes on it.
- **Two krakens touching** can swap arms on the sonar (nearest-body link; a replicated owner id would fix it).
- **Base entrance:** the GM turns it to the water by hand (Tweak, "Heading").
- **Asteroids** get no label of their own on sonar; Structure is the nearest.
- **Operations and Tactical** still show EE's old radar. Carlo does not use them.
- **Creatures have no 3D model**, so a 3D view does not show them.
- **Relay and Engineering noise mechanic:** an open idea.
- **MSVC:** Not tested. The Windows build comes from mingw (`submarine/tools/build-windows.sh`).
- **Translations:** new texts are not in the `.po` files; run the locale update.
- **Themes:** a PC keeps one theme when switching stations, and some EE images have blue-grey baked in.
- **Stills tool:** `seabed_render` has scenario 91's shapes copied in; update it when that map changes.
- **Kept upstream content, not reviewed:** `Asteroids.pack`, `comms_ship.lua`, `science_db.lua` and the space factions.
