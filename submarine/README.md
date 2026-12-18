# Submarine conversion: dev notes

Branch `submarine` = EE-2024.12.08 + our changes. Stay on this release: master uses the ECS object system.

- `guides/cpp-guide.md`, `guides/lua-guide.md`: the rules we follow.
- `tools/check.sh <file>`: checks one file against them (bash; on Windows use Git Bash). Needs luac5.3, luacheck, and a build in `../build` next to this repo.
- Build with the version pinned so builds can connect: `-DCMAKE_PROJECT_EmptyEpsilon_INCLUDE=<repo>/submarine/version.cmake` (see guides/cpp-guide.md).
- `tools/build-windows.sh`: cross-compiles a Windows build on Linux (mingw-w64) and zips it into `dist/` next to the repo. Test it with wine: `WINEPREFIX=<scratch dir> wine EmptyEpsilon.exe` from the unzipped folder.

## Station colours

Each station PC picks its UI theme once: Options, Interface Theme (saved as `guitheme` in that PC's EE options; `guitheme=<name>` on the command line also works). The sonar scope picks its own colours per station, so only the UI needs this.

- Sonar and the main screen: `amber`
- Weapons: `red`
- Helms: `default` (sea-green)

A PC that switches stations keeps its theme; restart EE after changing it so the screen background follows.

## Seabed

Every scenario gets a random seabed for free; the sonar draws it as the ping ring passes (shallow rock brightest). To shape it, call these from `init()` or the GM Lua console:

```lua
seabedSeed(42)                                          -- optional: the same seabed every run
seabedChannel({0, 0}, {5000, 2000}, {9000, 0}, 1500)    -- deep route along the waypoints, 1500 wide
seabedRidge({0, 3000}, {6000, 3000}, 1200)              -- rock wall; one waypoint makes a peak
seabedRidge({0, 0}, {2000, 0}, 250, 0.3)                -- optional height 0..1 (default 1): a low wall, e.g. a wreck
seabedClear()                                           -- remove the channels and ridges added so far
seabedImage("trench.png")                               -- instead of a seed: a picture as the seabed, see below
```

A generated seabed has all its water connected within 60 km of 0,0 (the server adds short channels where rock would close a pocket off). Walls you add yourself can close it again. A sub or creature placed in rock moves to the nearest open water; structures stay where they are put.

Later features win where they overlap, so a channel added after a ridge cuts a gap through it. The maths lives in `src/seabed.cpp`; its self-check: `cmake --build build --target seabed_check && build/seabed_check`.

### On the GM screen

- "Seabed: draw wall" and "Seabed: generate rocks" work click by click until you press Cancel. "Seabed: undo" takes back the last change of any kind, up to 100.
- Click a wall to select it (walls from the scenario file too), then "Copy wall", "Paste wall at click" or "Delete wall" (bottom left; the Delete key works too). An object under the click goes first.
- "Create..." has the structures (wreck, container, base, base entrance, pipeline) and mines. Turn one with Tweak, "Heading". Only containers and mines can be destroyed.

The "Seabed:" buttons exist in scenarios that call `addSeabedGMFunctions()` (`scripts/seabed_tools.lua`).

### A picture as the seabed

A greyscale PNG: **black is the deepest floor, white is rock**. From grey 222 (of 255) up it is a wall at the sub's depth. The picture is centred on 0,0 and spans 120 km from left to right; north is up. A square picture of 800 x 800 works well: the game keeps at most 400 pixels per side, 300 m each, so make walls at least 5 pixels wide at 800.

- "Seabed: save picture" writes the whole seabed as `seabed-1.png`, `seabed-2.png` and so on, and says where.
- "Seabed: open picture" lists the files it finds; click one to use it. It replaces all walls and channels; undo brings them back.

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
require("seabed_tools.lua")

function init()
    addCreatureGMFunctions()
    addSeabedGMFunctions()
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
