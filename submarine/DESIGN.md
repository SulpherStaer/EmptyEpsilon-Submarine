# Sonar design decisions

Agreed with Carlo on 2026-12-17. The handoff PDF in the workspace's reference/ folder has the background.

- **Display:** an expanding ping ring, like the Barotrauma GIF. Contacts appear as the ring passes over them, then fade.
- **Stations:**
  - **Sonar** (replaces Science): the full display and all sonar controls.
  - **Helms and Weapons:** a smaller copy with no controls. Helms uses it to navigate, Weapons to aim torpedoes.
  - **Main screen:** a sonar view. The main-screen client also plays the sound, since EE's Lua sound only plays on one machine.
- **Contact colours:** hostile subs use their faction colour from `factionInfo.lua`.
- **Sea monsters and fish:** scenario scripts and the GM can both place them, either as a new artifact-like object or as a ship with an identifier. They draw as a spooky, vague sonar image, so the ocean feels alive.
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
- **No scanning:** Sonar can tag a contact (for example ship, hostile or creature), and the tag shows on the other stations.
