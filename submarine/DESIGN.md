# Sonar design decisions

Agreed with Carlo on 2026-12-17. The handoff PDF in the workspace's reference/ folder has the background.

- **Display:** an expanding ping ring, like the Barotrauma GIF. Contacts appear as the ring passes over them, then fade.
- **Stations:**
  - **Sonar** (replaces Science): the full display and all sonar controls.
  - **Helms and Weapons:** a smaller copy with no controls. Helms uses it to navigate, Weapons to aim torpedoes.
  - **Main screen:** a sonar view. The main-screen client also plays the sound, since EE's Lua sound only plays on one machine.
- **Contact colours:** hostile subs use their faction colour from `factionInfo.lua`.
- **Sea monsters and fish:** scenario scripts and the GM can both place them. They draw as a spooky, vague sonar image, so the ocean feels alive.
  - **Built 2026-12-17 (decided with Sil):** creatures are CpuShips of a "Creatures" faction (every faction's enemy), so EE's AI, the GM's right-click orders and the GM "Create..." list work for free. Templates: Fish school, Shark, Kraken, Leviathan (`scripts/shiptemplates/customFrontier_Creatures.lua`).
  - **Shape and shadow (Sil):** an object's radar trace PNG is its top-down shape. The sonar samples it into at most 12 x 12 discs (brightness × alpha = thickness: white thick, grey a thin fin, black nothing), turned to the heading and scaled to the object's diameter. The discs cast the shadow (and, for ships, the echo; a creature's body is painted by its look), so the shadow matches the outline and thin parts cast short shadows (`SeabedObject::half_height`). This covers every object with a trace, ships included. Objects without one stay a sphere. A long-range ping with 5 creatures of 100 discs each costs about 1.5 ms (seabed_check).
  - **Looks** (mock-up `progress/review/I-creature-looks-mockup.png`) sit on top of that shape and are keyed on the trace name: `creature_fish` (a few bright sparks per fish, no shadow), `creature_leviathan` (soft, spilling past its outline, with fading ghosts of earlier pings), any other `creature_` trace the plain shape. Creatures get no faction ring and draw in the station's palette. Drawing guide and starter shapes (eel, manta, jellyfish too): `submarine/guides/creature-shapes.md`.
  - **Frozen at the ping (Sil):** nothing a creature shows changes between pings except the fade; its picture is seeded by object id and ping count and fixed when the ring passes.
  - **Swim wave (Sil):** a swimming creature's shape is bent sideways by amplitude × d × sin(phase − k·d), d = 0 at the head to 1 at the tail. Phase is the ping time times a rate, and both rate and amplitude grow with speed, so each ping catches another bend and a stopped or frozen creature is straight. Body and shadow use the same bend.
  - **Kraken fleet (Sil, built 2026-12-18):** the kraken is a body plus 8 arm ships (template "Kraken tentacle"), each with its own AI, hull and bite, leashed to the body at 1500 and dying with it. Arms have a fourth mode, guard, and any arm without a GM order throws itself in front of homing torpedoes aimed at the body. The sonar draws the arms as disc chains from body to tip, frozen at the ping like the rest. `spawnKraken(x, y)`; details in `submarine/guides/creature-shapes.md`.
  - **Behaviours** (Sil: flight, fight, freeze), in `scripts/creatures.lua` and as GM buttons acting on the selection: fight attacks the nearest player sub, flight swims away from it, freeze stops dead so passive sonar no longer hears it. Fish wander on their own; creatures don't answer hails.
- **Passive sonar:** a ship that pings gives itself away. Passive listeners get a rough position of the pinger, as the current script does.
- **Torpedoes:** stay EE homing missiles. Still to design: a dodge or countermeasure (Carlo is open to suggestions).
- **Data path (decided 2026-12-17, differs from the handoff PDF):** the server replicates a ping counter per ship, and each client detects echoes itself as its ring passes objects. EE sends every object to every client anyway, so this needs no Lua contact string.
- **Terrain or depth chart (Sil's idea; Carlo agreed 2026-12-17, "sure, sounds interesting"):** Draw seabed terrain under the sonar picture as a heightmap or contour chart, so the crew can see the terrain's shape. Pings could reveal or refresh the parts they reach. This fits the "single 2D plane" decision: the depth belongs to the terrain, not to the ships. Terrain lets a scenario build routes and caves. Carlo's concern: he doesn't want to prepare a heightmap for every scenario, so making terrain must take him almost no work.
  - **Decided 2026-12-17 (Sil):** (1) with no terrain set, a seabed is generated from a random seed, so every scenario has one for free; (2) Lua commands shape it from waypoints: `seabedSeed(n)`, `seabedChannel({x,y}, {x,y}, ..., width)` for routes and caves, `seabedRidge({x,y}, ..., width)` for walls; (3) later, optionally, a greyscale PNG (black deep, white shallow) painted in any editor. Terrain shows on sonar only for now; it does not block movement.
- **Sil's direction, 2026-12-17 evening (not yet built; needs Carlo's view):**
  - **Finer scale:** underwater there is always *something*, unlike empty space. Shorter sonar range, finer terrain detail and clutter; sizes are open to tuning.
  - **Each station sees something different:**
    - **Sonar** identifies contacts by clicking them (a small minigame) to tag them, e.g. moving or hostile.
    - **Weapons** shows tagged contacts as proper markers, separate from the terrain picture.
    - **Helms (navigation)** has a terrain map that rotates and scrolls with the ship, but only changes when Sonar pings. Each ping's terrain stacks onto what was there and fades very slowly or not at all, so navigation always knows where it is.
- **Decided by Sil, 2026-12-17 late:**
  - **Memory model:** Sonar doesn't remember but can refresh; every other station remembers but can't refresh. It is up to Sonar to say "this is a fish", "that is a boat".
  - **Tagged contacts** stay on Sonar's picture; on Weapons they stay where they were last seen until the next ping updates them.
  - **Sonar interface** helps by highlighting moving things; how, and what the player does to classify, is still open.
  - **Range:** fine-grained at close range, coarse at long range. Built: Sonar picks Short 2 km / Medium 6 km / Long 18 km; every ping has the same number of samples, so short is sharp and long is blurry. Other stations' scopes follow the last ping's range.
  - **Passive sonar** should show things too, mostly moving (noisy) ones; active ping is for when you really need to know where something is.
- **Design principle (Sil, 2026-12-17):** players have no sonar-operator training, so every display must be readable at a glance and make them feel qualified. Prefer pictures that explain themselves (shapes, shadows, streaks on the one circle) over realistic but expert-only displays such as a passive waterfall.
- **Station colours (Sil, 2026-12-17):** Weapons red (screen and scope), Helms keeps today's sea-green (not teal: too "space"), Sonar and the main screen amber with the red/amber scope. Each station PC picks its theme with EE's existing "guitheme" preference (amber, red, default = sea-green).
- **Passive display (Sil, 2026-12-17):** strobes don't fade with time; each bearing keeps what the last sweep painted until the sweep passes again with new information. The rim bars outside the circle stay live (current loudness).
- **Rock blocks echoes (2026-12-18):** a contact behind rock that the ping's sound path cannot clear gives no echo (`seabedLineOfSight`), the same rule that shadows the terrain. A sub can hide in a cave or behind a ridge from active sonar; passive still hears it if it moves.
- **No scanning:** Sonar can tag a contact (for example ship, hostile or creature), and the tag shows on the other stations.
