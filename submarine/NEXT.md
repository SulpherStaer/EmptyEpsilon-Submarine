# Next steps

Backlog for the next session, written 2026-12-17 at the end of the session that built the red/amber sonar. Decisions live in DESIGN.md; this file lists what is still to do.

## State on `submarine` (local, not yet pushed)

- **Active sonar:** expanding ping ring; JW-Fisher-style red/amber picture; seabed terrain with shadows (`seabedSeed`, `seabedChannel`, `seabedRidge` with optional height, `seabedClear`); Short/Medium/Long range (2/6/18 km).
- **Passive sonar (Sonar station only):** sweep line, bearing streaks that hold until the next sweep, live rim bars for loudness.
- **Stations:** the sonar is the big circle on Sonar, Helms, Weapons and the main screen. Colours per PC with `guitheme`: red Weapons, sea-green Helms, amber Sonar and main screen.
- **Sea creatures:** Fish school, Shark, Kraken (a body plus 8 arm ships, `spawnKraken`), Leviathan as CpuShips in faction "Creatures", each with its own sonar look on a shape and shadow taken from its radar trace (ships too), bent by a swim wave and frozen between pings; flight/fight/freeze from `creatures.lua` and the GM buttons (DESIGN.md).
- **Tools:** `submarine/tools/run-test.sh` (muted test game), `seabed_check`, `passive_sonar_check`, `seabed_render` (offline stills), `scenario_91_seabed_test.lua` (known test map, truth image `submarine/seabed-test-map.png`).

- **Showboat (scenario 92):** the demo for Carlo: flat floor with clear canyon walls, a side cave with a hiding sub, skittish fish, a guard shark, a frozen kraken in a cliff basin.
- **Rock blocks echoes:** a wall (rock above the sub's depth) between the sub and a contact hides it from active sonar (`seabedLineOfSight`); rock within the contact's radius + 300 m is ignored, since a contact may sit against it. On random seabeds this hides about 15% of contacts 3 km away.
- **Windows build:** `submarine/tools/build-windows.sh` cross-compiles with mingw-w64 into a zip in `dist/`; tested under wine only.

## Cleanup branch (2026-12-18)

Branch `cleanup` strips upstream content the sub sim never uses: upstream scenarios, tutorials and their Lua libraries, space ship templates and stations, the Angryfly and msgamedev packs, music, non-English translations, Android/macOS builds, CI, docker, netboot, the Discord bot. Windows zip 276 MB -> 58 MB. Showboat, 90 and 91 run with no errors or warnings on 8 stations plus the main screen. Merged into `submarine` (fast-forward) on 2026-12-18 after a GM-screen + torpedo test and a wine test of the zip; pushed and released as `submarine-2026.12.18.2` (asks Carlo which stations he uses and whether he wants music).
- **C++ (done 2026-12-18):** Discord and Steam integration, the tutorial system, BlackHole, WormHole and Planet are gone. **All crew stations stay** until Carlo says which he uses (Sil); Operations still embeds upstream's Science screen. Hardware (DMX lights) and the HTTP server stay. Not compiled under MSVC.
- **Left in on purpose:** `Asteroids.pack` (Showboat places an Asteroid), the supply-drop/warp-jammer/artifact models (the engine asks for them by name), `comms_ship.lua`, `science_db.lua` and the space factions (not reviewed yet).
- **Tested 2026-12-18:** GM screen (Create panel, placing a creature), a torpedo fired from Weapons killing a shark, explosions on the main screen, supply drop, warp jammer, artifact, mine, asteroids and nebula on screen; wine run of the zip (server + Weapons, Sonar, main screen). Not tested: hails. Probes have no 3D model any more (the Test Sub cannot launch them).

## Carlo asked for, not built yet

1. **Creature sounds:** placeholders are in (`resources/sfx/customFrontier/creature-*.wav`, table at the top of `creatures.lua`), played on the main screen. Sil listened on 2026-12-18 and found all sounds good; real ones can still come from Carlo.
2. **Tagging instead of scanning:** Sonar tags contacts (ship, hostile, creature) and the tags show on the other stations.
3. **Done, merged into `submarine` (2026-12-18):** dodge warning, electrified hull, neutral creatures, softer kraken, walls that stop the sub, height-line map for Relay and GM, own torpedo plotted. See DESIGN.md. Balance numbers are first guesses.
4. **Leftover stations:** Tactical and Operations still show the old radar. Carlo never uses them (2026-12-18), so they are left as they are. Open: a Relay/Engineering noise mechanic.
5. **Second feedback round, built 2026-12-18** (branch `carlo-feedback-2`): hull charger at 150% power, half torpedo damage, instruments on the main screen, walls that block creatures and destroy torpedoes, GM wall drawing and rock scattering. Not done: AI subs still fire at targets behind rock, so they waste torpedoes on it; bites reach through a thin wall. Carlo supplies replacement sounds later, no music. He saw no slowdown on Engineering, so the freezes in the off-screen test were the test's.

## Sil's direction, for later (Sil said "later" on 2026-12-17)

6. **Sonar classifies, other stations remember** (DESIGN.md "Memory model"):
   - Sonar tags contacts; how is an open design. Claude proposed a cyan "moving" ring on echoes that sit on a passive streak (`progress/review/mockup-passive-vs-active.png`); Sil has NOT approved it.
   - Weapons shows tagged contacts where they were last seen until the next ping. This also fixes a known leak: today Weapons can click-target a contact sonar hasn't found, and its marker tracks it live.
   - Helms gets a heading-up map that scrolls and turns with the sub, built up from each ping and fading very slowly or not at all.
7. **Greyscale PNG heightmap import:** the third terrain layer agreed with Carlo. Solid walls are not wanted for now.

Floor brightness and the rim bars are fine as they are (Sil, 2026-12-17).

## Loose ends

- **Creatures, not done yet:** no sounds; no 3D model (nothing shows them on a 3D view, only sonar and the GM map); a creature the GM creates under another faction only becomes a creature if its template is listed in `creatures.lua`; sizes, speeds and bite strength are first guesses; scripted creatures start idle (EE's default for `CpuShip()`) until the GM or the script gives an order; the fourth F (Sil: "too tropy") is left out; the eel, manta and jellyfish shapes have no templates yet (the guide `submarine/guides/creature-shapes.md` shows how to add one); a shape is cut into 12 x 12 discs, so features under about 3 pixels of a 32-pixel trace are lost. Show Carlo the looks (`progress/review/J-creatures-*.png`).
- **Kraken, not done yet:** balance is a first guess (arm speed 60, 120 while the body flees; hull one large homing torpedo; bite 3 every 3 s; body unchanged). The arms are meant to miss some torpedoes (Sil); the block rate at speed 60 is not measured yet. Two krakens touching can swap arms on the sonar (nearest-body link; a replicated owner id would fix it). Torpedoes from two subs at once were not tested. Show Carlo `progress/review/K-kraken-*.png` (taken with the earlier fast, tough arms).
- **Carlo hasn't seen** the red/amber look, the passive streaks or the station colours; he approved the older green look. Refresh `progress/send-to-carlo/` with current screenshots and ask him.
- **Push:** the session's commits are only local. Push `submarine` to GitHub when Sil agrees.
- **MSVC:** nothing from this session was built under MSVC. Every machine needs our build: the seabed adds networked values a stock client misreads.
- **Translations:** new strings (Short, Medium, Long, the creature names and GM buttons, ...) aren't in the `.po` files; run the locale update.
- **Themes:** a PC keeps one theme when switching stations (automatic switching needs a hook in station setup); some EE images have blue-grey baked in; the hostile faction ring is hard to see on the red Weapons scope.
- **Stills tool:** `seabed_render` has scenario 91's shapes copied in; update it when that map changes.
- **Leftover agent worktrees** under `.claude/worktrees/` (ignored by git) can be removed.
