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
- **No scanning:** Sonar can tag a contact (for example ship, hostile or creature), and the tag shows on the other stations.
