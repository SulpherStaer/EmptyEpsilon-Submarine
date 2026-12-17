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
seabedClear()                                           -- remove all channels and ridges
```

Later features win where they overlap, so a channel added after a ridge cuts a gap through it. The maths lives in `src/seabed.cpp`; its self-check: `cmake --build build --target seabed_check && build/seabed_check`.
