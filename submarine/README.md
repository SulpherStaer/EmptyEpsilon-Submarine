# Submarine conversion: dev notes

Branch `submarine` = EE-2024.12.08 + our changes. Stay on this release: master uses the ECS object system.

- `guides/cpp-guide.md`, `guides/lua-guide.md`: the rules we follow.
- `documentation_standard.md`: the rules for comments, guides and in-game text.
- `../.claude/settings.json`: after each edit by Claude Code, runs `tools/hook.sh` (`tools/check.sh` on that file) and `tools/comment_standard.py` (comments against the documentation standard). Start Claude Code in this repo, or the hooks do not load.
- `CHANGELOG.md`: what changed per release. Its headings are the release tags without `submarine-`, not the network version. Add the new one before building; it goes into the zip.
- `tools/check.sh <file>`: checks one file against them (bash; on Windows use Git Bash). Needs luac5.3, luacheck, and a build in `../build` next to this repo.
- `tools/build.sh`: builds the Linux game in `../build`, with the version pinned so builds can connect. Use it instead of a bare `cmake --build`: it refuses to start while another build uses the folder.
- `tools/build-windows.sh`: cross-compiles a Windows build on Linux (mingw-w64) and zips it into `dist/` next to the repo. Test it with wine: `WINEPREFIX=<scratch dir> wine EmptyEpsilon.exe` from the unzipped folder.
- `tools/smoke-test.sh`: opens every station without a window, lists problems from their logs and saves one sheet with a picture of each. Look at the sheet: a blank station logs nothing.
- `tools/decoy-test.sh`: checks what torpedoes do with decoys, in a real game without a window. Run it after a change to torpedoes or decoys.
- `tools/dead-code.sh`: lists functions nothing calls, from the linker and from cppcheck. Look each one up before removing it.

## Station colours

Each station PC picks its UI theme once: Options, Interface Theme (saved as `guitheme` in that PC's EE options; `guitheme=<name>` on the command line also works). The sonar scope picks its own colours per station, so only the UI needs this.

- Sonar and the main screen: `amber`
- Weapons: `red`
- Helms: `default` (sea-green)

A PC that switches stations keeps its theme; restart EE after changing it so the screen background follows.

### Hull picture

`resources/gui/background/hull.png` is behind every station and menu; a file with the same name replaces it. Make it square and grey, because the game tints it in the theme's colour. It fills the height of the screen and repeats to the left and right, so its left and right edges have to match. `hullShade.png` darkens the corners, `resources/gui/bezel.png` is the ring around a scope and `bezelLight.png` its light.

`python3 submarine/tools/make_hull_images.py` (needs numpy and Pillow) draws all of these and the buttons. It overwrites them, so it also overwrites your own picture.

## Seabed

Every scenario gets a random seabed for free; the sonar draws it as the ping ring passes (shallow rock brightest). It never blocks a sub: only walls you add do. To shape it, call these from `init()` or the GM Lua console:

```lua
seabedSeed(42)                                          -- optional: the same seabed every run
seabedChannel({0, 0}, {5000, 2000}, {9000, 0}, 1500)    -- deep route along the waypoints, 1500 wide
seabedRidge({0, 3000}, {6000, 3000}, 1200)              -- rock wall; one waypoint makes a peak
seabedRidge({0, 0}, {2000, 0}, 250, 0.3)                -- optional height 0..1 (default 1): a low wall, e.g. a wreck
seabedClear()                                           -- remove the channels and ridges added so far
seabedImage("trench.png")                               -- instead of a seed: a picture as the seabed, see below
```

A sub or creature placed in a wall moves to the nearest open water; structures stay where they are put.

Later features win where they overlap, so a channel added after a ridge cuts a gap through it. A ridge only raises the seabed: a low one over a wall changes nothing. The maths lives in `src/seabed.cpp`; its self-check: `cmake --build build --target seabed_check && build/seabed_check`.

### On the GM screen

"Edit map" (top left) swaps the GM's buttons for the map tools. While it is open, the left mouse button only works on walls, never on subs or creatures; the right one still moves the map. "Done editing" or Escape brings the normal buttons back.

- **Draw wall:** hold the mouse button and draw. **Straight wall:** drag from one end to the other. Both offer three shapes, at the bottom of the menu:
  - **Wall** stops subs, creatures and torpedoes.
  - **Low** (a low wall) lets them pass, but shows on sonar as a ridge.
  - **Hill** lets them pass too, and rises gently: 6 km across.
- **Erase:** rub over rock. Only the part under the circle goes, so it can open a gap in a wall. The circle stays the same size on screen: zoom in to erase finely.
- **Scatter rocks:** the rocks under the mouse are the ones a click places. Any too close to a sub or creature are left out.
- Lines show what is there: orange blocks, blue is passable.
- **Select / move:** click a wall and its points show. Drag the wall to move it whole, or one point to bend it. Or press "Copy wall" (every click places a copy) or "Delete wall" (or the Delete key).
- **Undo:** takes back the last change of any kind, up to 100.

Outside "Edit map":

- "Create..." has the structures (wreck, container, base, base entrance, pipeline) and mines. Turn one with Tweak, "Heading". Only containers and mines can be destroyed.

### A picture as the seabed

A greyscale PNG: **black is the deepest floor, white is rock**. From grey 222 (of 255) up it is a wall at the sub's depth. The picture is centred on 0,0 and spans 120 km from left to right; north is up. Beyond the picture the generated seabed carries on. A square picture of 800 x 800 works well: the game keeps at most 400 pixels per side, 300 m each, so make walls at least 5 pixels wide at 800.

- "Edit map", "Save picture" writes the whole seabed as `seabed-1.png`, `seabed-2.png` and so on, and says where.
- "Edit map", "Open picture" lists the files it finds; click one to use it. It replaces all walls and channels; undo brings them back.

Where the files go, on the server's computer only (players get the seabed over the network, once, under 200 KB):

- Windows: `resources\seabeds` next to `EmptyEpsilon.exe`
- Linux: `~/.emptyepsilon/resources/seabeds`

### Copy scenario

"Copy scenario" puts Lua on the clipboard: the seabed, and every object with its faction. A message confirms it. Paste it into the `init()` of a file like this, saved as `scripts/scenario_<number>_<name>.lua`:

```lua
-- Name: My scenario
-- Description: What it is about.
-- Type: Mission
require("sonar_system.lua")
require("creatures.lua")

function init()
    addCreatureGMFunctions()
    onNewPlayerShip(function(ship)
        enableSonarSystem(ship)
    end)
    -- paste here
end

function update(delta)
    updateSonar(delta)
    updateCreatures(delta)
end
```

A scenario that uses a picture needs that PNG in the seabeds folder too. Orders that point at another object (attack, defend, formation) are not copied.
