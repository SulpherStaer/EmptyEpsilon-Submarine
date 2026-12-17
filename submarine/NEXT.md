# Next steps

Backlog for the next session, written 2026-12-17 at the end of the session that built the red/amber sonar. Decisions live in DESIGN.md; this file lists what is still to do.

## State on `submarine` (local, not yet pushed)

- **Active sonar:** expanding ping ring; JW-Fisher-style red/amber picture; seabed terrain with shadows (`seabedSeed`, `seabedChannel`, `seabedRidge` with optional height, `seabedClear`); Short/Medium/Long range (2/6/18 km).
- **Passive sonar (Sonar station only):** sweep line, bearing streaks that hold until the next sweep, live rim bars for loudness.
- **Stations:** the sonar is the big circle on Sonar, Helms, Weapons and the main screen. Colours per PC with `guitheme`: red Weapons, sea-green Helms, amber Sonar and main screen.
- **Sea creatures:** Fish school, Shark, Kraken, Leviathan as CpuShips in faction "Creatures", each with its own sonar look on a shape and shadow taken from its radar trace (ships too), bent by a swim wave and frozen between pings; flight/fight/freeze from `creatures.lua` and the GM buttons (DESIGN.md).
- **Tools:** `submarine/tools/run-test.sh` (muted test game), `seabed_check`, `passive_sonar_check`, `seabed_render` (offline stills), `scenario_91_seabed_test.lua` (known test map, truth image `submarine/seabed-test-map.png`).

## Carlo asked for, not built yet

1. **Kraken fleet** (design from Sil, via team-lead 2026-12-17): the Kraken body (template "Kraken", trace = mantle and head) plus 8 "Kraken tentacle" CpuShips (hidden from GM Create if possible), each with its own AI, hull and small bite. `spawnKraken(x, y)` in `creatures.lua`; `updateCreatures` gives a tentacle-less body its tentacles and destroys them when the body dies. Leash 1.5 km back to the body. Modes per tentacle: fight, flight, freeze, guard (GM buttons on the body apply to all its tentacles). Guard: on a 0.25 s Lua tick, a tentacle flies (orderFlyTowardsBlind) into the line between an incoming homing torpedo and the body, 300-500 m out, one guard per torpedo; with no torpedoes it sits between the body and the nearest sub. Sonar draws each arm as a chain of shape discs from the body's edge to its tentacle, linked by the nearest-body heuristic (shortcut; a replicated owner id if two krakens cross-link).
2. **Creature sounds:** each creature its own sound. Passive sonar already hears moving creatures like any other contact.
3. **Tagging instead of scanning:** Sonar tags contacts (ship, hostile, creature) and the tags show on the other stations.
4. **Torpedo countermeasure or dodge:** needs a design talk with Carlo first.
5. **Leftover stations:** whether Operations and Single Pilot keep any scan features, and a Relay/Engineering noise mechanic. Ask Carlo.

## Sil's direction, for later (Sil said "later" on 2026-12-17)

6. **Sonar classifies, other stations remember** (DESIGN.md "Memory model"):
   - Sonar tags contacts; how is an open design. Claude proposed a cyan "moving" ring on echoes that sit on a passive streak (`progress/review/mockup-passive-vs-active.png`); Sil has NOT approved it.
   - Weapons shows tagged contacts where they were last seen until the next ping. This also fixes a known leak: today Weapons can click-target a contact sonar hasn't found, and its marker tracks it live.
   - Helms gets a heading-up map that scrolls and turns with the sub, built up from each ping and fading very slowly or not at all.
7. **Greyscale PNG heightmap import:** the third terrain layer agreed with Carlo. Solid walls are not wanted for now.

Floor brightness and the rim bars are fine as they are (Sil, 2026-12-17).

## Loose ends

- **Creatures, not done yet:** no sounds; no 3D model (nothing shows them on a 3D view, only sonar and the GM map); a creature the GM creates under another faction only becomes a creature if its template is listed in `creatures.lua`; sizes, speeds and bite strength are first guesses; scripted creatures start idle (EE's default for `CpuShip()`) until the GM or the script gives an order; the fourth F (Sil: "too tropy") is left out; the eel, manta and jellyfish shapes have no templates yet (the guide `submarine/guides/creature-shapes.md` shows how to add one); a shape is cut into 12 x 12 discs, so features under about 3 pixels of a 32-pixel trace are lost. Show Carlo the looks (`progress/review/J-creatures-*.png`).
- **Carlo hasn't seen** the red/amber look, the passive streaks or the station colours; he approved the older green look. Refresh `progress/send-to-carlo/` with current screenshots and ask him.
- **Push:** the session's commits are only local. Push `submarine` to GitHub when Sil agrees.
- **MSVC:** nothing from this session was built under MSVC. Every machine needs our build: the seabed adds networked values a stock client misreads.
- **Translations:** new strings (Short, Medium, Long, the creature names and GM buttons, ...) aren't in the `.po` files; run the locale update.
- **Themes:** a PC keeps one theme when switching stations (automatic switching needs a hook in station setup); some EE images have blue-grey baked in; the hostile faction ring is hard to see on the red Weapons scope.
- **Stills tool:** `seabed_render` has scenario 91's shapes copied in; update it when that map changes.
- **Leftover agent worktrees** under `.claude/worktrees/` (ignored by git) can be removed.
