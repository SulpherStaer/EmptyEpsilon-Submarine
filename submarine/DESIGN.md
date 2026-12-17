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
- **No scanning:** Sonar can tag a contact (for example ship, hostile or creature), and the tag shows on the other stations.
