# Next steps

Backlog for the next session, written 2026-12-17 at the end of the session that built the red/amber sonar. Decisions live in DESIGN.md; this file lists what is still to do.

## State on `submarine` (local, not yet pushed)

- **Active sonar:** expanding ping ring; JW-Fisher-style red/amber picture; seabed terrain with shadows (`seabedSeed`, `seabedChannel`, `seabedRidge` with optional height, `seabedClear`); Short/Medium/Long range (2/6/18 km).
- **Passive sonar (Sonar station only):** sweep line, bearing streaks that hold until the next sweep, live rim bars for loudness.
- **Stations:** the sonar is the big circle on Sonar, Helms, Weapons and the main screen. Colours per PC with `guitheme`: red Weapons, sea-green Helms, amber Sonar and main screen.
- **Tools:** `submarine/tools/run-test.sh` (muted test game), `seabed_check`, `passive_sonar_check`, `seabed_render` (offline stills), `scenario_91_seabed_test.lua` (known test map, truth image `submarine/seabed-test-map.png`).

## Carlo asked for, not built yet

1. **Sea monsters and fish:** placed by scenario scripts and the GM, drawn as a spooky, vague sonar image, each with its own sound. The maths for floating objects with detached shadows exists in `seabedSonarReturns`; what's missing is the game object, its sonar look and the GM/Lua way to place it.
2. **Tagging instead of scanning:** Sonar tags contacts (ship, hostile, creature) and the tags show on the other stations.
3. **Torpedo countermeasure or dodge:** needs a design talk with Carlo first.
4. **Leftover stations:** whether Operations and Single Pilot keep any scan features, and a Relay/Engineering noise mechanic. Ask Carlo.

## Sil's direction, not built yet

5. **Sonar classifies, other stations remember** (DESIGN.md "Memory model"):
   - Sonar tags contacts. Start simple: an echo that sits on a passive streak gets a "moving" ring (see `progress/review/mockup-passive-vs-active.png`); then a small click minigame to classify (open design).
   - Weapons shows tagged contacts where they were last seen until the next ping. This also fixes a known leak: today Weapons can click-target a contact sonar hasn't found, and its marker tracks it live.
   - Helms gets a heading-up map that scrolls and turns with the sub, built up from each ping and fading very slowly or not at all.
6. **Floor brightness on random seabeds:** at Short range large shallow areas glow bright orange, because colour follows absolute height. Colour by how much something stands out from the local floor instead.
7. **Rim bar polish:** the bars are stair-stepped blobs; make them smooth, solid level bars. The meter band also shrinks the Sonar scope.
8. **Solid terrain (optional):** walls that stop the sub. The height function is shared code, so the server can use it.
9. **Greyscale PNG heightmap import (optional, later):** the third terrain layer agreed with Carlo.

## Loose ends

- **Carlo hasn't seen** the red/amber look, the passive streaks or the station colours; he approved the older green look. Refresh `progress/send-to-carlo/` with current screenshots and ask him.
- **Push:** the session's commits are only local. Push `submarine` to GitHub when Sil agrees.
- **MSVC:** nothing from this session was built under MSVC. Every machine needs our build: the seabed adds networked values a stock client misreads.
- **Translations:** new strings (Short, Medium, Long, ...) aren't in the `.po` files; run the locale update.
- **Themes:** a PC keeps one theme when switching stations (automatic switching needs a hook in station setup); some EE images have blue-grey baked in; the hostile faction ring is hard to see on the red Weapons scope.
- **Stills tool:** `seabed_render` has scenario 91's shapes copied in; update it when that map changes.
- **Leftover agent worktrees** under `.claude/worktrees/` (ignored by git) can be removed.
