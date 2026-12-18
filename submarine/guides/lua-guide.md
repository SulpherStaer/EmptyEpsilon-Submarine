# EmptyEpsilon Lua guide (EE-2024.12.08, for WoW-addon Lua writers)

Scope: the **pre-ECS** codebase in `src-EmptyEpsilon` (`src/spaceObjects/...`) and `src-SeriousProton`, both at tag EE-2024.12.08. Online docs and wiki pages written for current upstream `master` describe the ECS rewrite (`src/components`, `src/systems`), where the Lua API differs. Don't copy from them without checking against this tree.

Paths are relative to `src-SeriousProton/` (marked **SP**) or `src-EmptyEpsilon/` (marked **EE**).

Your house standard ("Lua diamond standard") applies to all of **our** files. Upstream files (`scripts/*.lua` that ship with EE) keep their own style. Don't reformat them, and don't hold them to luacheck.

---

## 1. Lua version and sandbox

### 1.1 It is Lua 5.3.1, not 5.1

`SP libs/lua/lua.h:19-22` defines `LUA_VERSION_NUM 503`, release "1". No `LUA_COMPAT_*` flag is defined anywhere (`SP libs/lua/CMakeLists.txt` sets none), so the 5.1/5.2 compatibility shims are off. SeriousProton hand-patched one exception: the deprecated math functions are force-enabled (`SP libs/lua/lmathlib.c:301,373`, `#if` commented out).

| Topic | WoW (5.1) | EE (5.3.1 sandbox) |
|---|---|---|
| Numbers | double only | **integer and float subtypes**. `7 // 2 == 3`, `7 / 2 == 3.5`, `4 / 2 == 2.0`. `math.type(x)` tells you which. |
| Number to string | `tostring(2) -> "2"` | `tostring(4/2) -> "2.0"`. Use `math.floor`/`//` (these return integers) or `string.format("%d", n)` before showing a number to players. |
| `string.format("%d", 2.5)` | truncates | **error**: "number has no integer representation" |
| `irandom(1, 2.5)` | n/a | **error**, because it uses `luaL_checkinteger` (`SP src/scriptInterface.cpp:27-28`). |
| `unpack` | global | **gone**. Use `table.unpack` (no `LUA_COMPAT_UNPACK`, `SP libs/lua/ltablib.c:352`). |
| `table.getn`, `table.maxn`, `setfenv`, `getfenv`, `loadstring` | exist | gone |
| `math.atan2`, `math.pow`, `math.log10` | exist | **still exist** (SP patch above). `math.atan(y, x)` with two arguments also works. **Under a 5.1 interpreter, two-argument `math.atan` silently ignores `x`.** |
| Bit ops | `bit.band` (WoW lib) | native operators `& \| ~ << >> ~` on integers. `bit32` is **not** loaded (`SP src/scriptInterface.cpp:106`). |
| `goto` / labels | no | yes (5.2+) |
| `#t` | border of the sequence | same rule. Holes are still undefined. `ipairs` stops at the first nil. |
| `string.pack`, `table.move`, `math.tointeger`, `math.ult` | no | yes |

### 1.2 What the sandbox actually gives you

Lua state setup is `SP src/scriptInterface.cpp:98-224`:

- **Libraries loaded:** base, `table`, `string`, `math` only (`:98-109`). There is **no** `os`, `io`, `coroutine`, `debug`, `package`, `utf8` or `bit32`. So there's no `os.time()` or `os.clock()`: use `getScenarioTime()` (it pauses with the game, `EE src/gameGlobalInfo.cpp:410-419`) or add up `delta` yourself.
- **Base functions whitelisted** (`:112-116`): `assert error getmetatable ipairs next pairs pcall print rawequal rawget rawlen rawset require select setmetatable tonumber tostring type xpcall`. There is **no** `load`, `dofile` or `collectgarbage`.
- **One shared `lua_State` and one environment table per script** (`:79`, `:144-224`). Each `ScriptObject` (the scenario, each comms script, each `Script()`) gets its own `_G`, so globals don't leak between them. Object wrappers, however, live in the **shared registry** (see 2.6).
- `string`, `table` and `math` are **per-script copies** (`:160-194`). If you add `string.foo` (as `luax.lua` does), call it as `string.foo(s)`. `s:foo()` won't find it, because the string metatable points at the original library (comment at `:131-137`).
- `print(...)` and `log(...)` go to the EE log; `print` also goes to the in-game Lua console (`EE src/gameGlobalInfo.cpp:820-853`). `toJSON` and `fromJSON` also exist (`:923,977`).
- `getmetatable(obj)` returns the string `"sandbox"` for engine objects (`SP src/scriptInterfaceMagic.h:618-620`). You can't patch classes, only individual instances.
- **CPU limit:** off by default. It can be set with the preference `script_cycle_limit` (`EE src/gameGlobalInfo.cpp:252-254`), in which case a runaway loop errors with "Max execution limit reached" (`SP src/scriptInterface.cpp:453`). Without it, an infinite loop **freezes the server**.

### 1.3 Tooling: luac and luacheck

- `luac -p` **must be a 5.3 luac**. The `luac` on this machine is 5.1.5 (`luac -v`). It rejects valid 5.3 code (`//`, `&`, `goto`) and misses 5.3-only errors. Install it with `sudo apt install lua5.3`, then run `luac5.3 -p file.lua`. (Not installed by this agent.)
- luacheck 1.2.0 is installed at `~/.local/bin/luacheck`. Run it from the folder holding `.luacheckrc`, with **files before options**: `--only` and `--globals` take lists and swallow the file names that follow them.
- Don't use `std = "lua53"`. It allows `os`, `io`, `load` and so on, which crash at runtime here. Use the sandbox std below.

The `.luacheckrc` sits at the repo root. The engine names are extracted from every `REGISTER_SCRIPT_FUNCTION[_NAMED]` and `REGISTER_SCRIPT_[SUB]CLASS[_NO_CREATE]` in both trees. It was tested against all upstream `scripts/**.lua`, and no engine name was reported as undefined.

Run `submarine/tools/check.sh <file>` to apply it, plus the other checks.

**Names:** full English words, except `i`/`j`/`k` loop counters and the coordinate names `x`, `y`, `dx`, `dy` (Sil, 2026-12-17).

**Loops:** never `for _, item in ipairs(list)`, because `_` is the translate function. Use `for index = 1, #list do local item = list[index]`. No luacheck `ignore` rules: a loop whose counter is unused is a bug, so fix it or comment it out with a TODO.

**Translation:** wrap every player-visible string in `_("context", "text")` in our files (Sil, 2026-12-17). That's how text gets renamed or translated through `resources/locale/*.po` without touching code. The C++ equivalent is `tr()`.

Current result on Carlo's two files: 7 warnings in `sonar_system.lua` (complexity 13 and 14, a global helper, an unused loop variable) and 15 in `scenario_10_empty.lua` (globals, whitespace, line length, unused loop variables). See section 5.

---

## 2. Scripting model

### 2.1 Scenario files

- The header is parsed from leading `--` comment lines in the form `Key: value` (`EE src/scenarioInfo.cpp:60-115`). The keys are:
  - `Name`
  - `Description` (it can continue on following `--` lines)
  - `Type` or `Category`; a missing one logs a warning and files the scenario under "Unknown"
  - `Author`
  - `Setting[Key]: description`, with options written `Key[Option]: text` and `Key[Option|Default]`; read them with `getScenarioSetting("Key")` (`EE src/gameGlobalInfo.cpp:523-536`)
  - `Variation[Name]`

  See `scripts/scenario_92_showboat.lua` for the header lines; upstream's `scenario_03_waves.lua:6-9` (tag EE-2024.12.08) has a Setting example.
- Load order (`SP src/scriptInterface.cpp:226-284`):
  1. The whole file runs top to bottom.
  2. Then the global `init()` is called, if it exists (`:270`).
  3. After that the engine calls the global `update(delta)` every frame (`:483-506`).

  `delta` is game-speed scaled, clamped to `[0.001, 0.5]` seconds, and multiplied by 0 when paused (`SP src/engine.cpp:133-138`).
- **Our scenarios:** put them in `scripts/` as a **new** file, e.g. `scenario_90_submarine.lua`. Scripts are found through resource providers, in this order (`EE src/main.cpp:185-203`):
  1. `resources/mods/<mod>/`
  2. `resources/`
  3. `scripts/`
  4. `~/.emptyepsilon/resources|scripts/`

  A mod folder can override upstream files without editing them.

### 2.2 `require`

This is EE's own function, not Lua's (`EE src/script.cpp:41-88`):

- It takes a **literal resource path including `.lua`**: `require("sonar_system.lua")`. `require("sonar_system")` fails with "Script not found".
- It has **no cache**. Every call re-runs the file, which resets its file-level `local`s. Require each module **once**, from the scenario.
- The file runs in the **caller's environment**, so its globals become the caller's globals.
- It returns whatever the chunk returns (`:84`), so `local sonar = require("sonar_system.lua")` with `return M` at the end of the module works. Use that to keep globals down.
- It also loads `locale/<file>.<lang>.po` for that file.

### 2.3 `Script()` sub-scripts

`Script():run("file.lua")` (`EE src/script.cpp:7-39`) creates a **separate environment** with its own `init` and `update`, and keeps it running until `destroyScript()` or `:destroy()`. Only strings cross the boundary, via `script:setVariable(name, value)`. Use it for self-contained subsystems. A shared module (`require`) is simpler when you need shared state.

### 2.4 Comms

- Set comms with `obj:setCommsScript("comms_x.lua")`, where `""` disables comms, or with `obj:setCommsFunction(fn)` (`EE src/spaceObjects/spaceObject.cpp:78-95`).
- Comms scripts receive the globals `comms_source` (the player ship) and `comms_target` (`EE src/commsScriptInterface.cpp:99-105`).
- Write the reply text with `setCommsMessage(text)`. Add player options with `addCommsReply(text, function(comms_source, comms_target) ... end)` (`:6-22`).
- Defaults are `scripts/comms_ship.lua` and `scripts/comms_station.lua` (`scripts/README.md`).

### 2.5 Ship templates

They are **not** `shipTemplates_*.lua`. `scripts/shipTemplates.lua` `require`s `scripts/shiptemplates/*.lua` (`scripts/shipTemplates.lua:15-27`). They run **at program start on every machine, server and clients** (`EE src/main.cpp:358-364`), and a Lua error there calls **`exit(1)`**. All machines need identical template files (`scripts/README.md`: "should be equal on the server and all clients"). Add your submarine templates as a new `shiptemplates/submarines.lua` plus one `require` line, or override through a mod folder.

### 2.6 GM functions, callbacks and utils

- `addGMFunction(_("buttonGM", "Label"), fn)`, `removeGMFunction(name)` and `clearGMFunctions()` add or remove GM screen buttons (`EE src/GMScriptCallback.cpp:10-56`). `onGMClick(fn)` gives you map clicks (`:102`), and `getGMSelection()` returns the selected objects.
- `onNewPlayerShip(fn)` fires for crew-spawned **and** script-created `PlayerSpaceship`s. It fires on that ship's **first update tick**, not inside the constructor (`EE src/spaceObjects/playerSpaceship.cpp:961-965`). A ship you create in `init()` will **also** pass through this callback, so don't enrol it in both places.
- `utils.lua` provides these (use them instead of re-deriving):
  - `distance(a, b[, c, d])` (`:40`)
  - `angleRotation` (`:82`) and `angleHeading` (`:127`, 0 = north, which is what players call bearing)
  - `vectorFromAngle` (`:146`)
  - `setCirclePos` (`:171`)
  - `formatTime` (`:327`)

  Upstream's `luax.lua`, `ee.lua` and `utils_customElements.lua` were removed in the cleanup; get them from tag EE-2024.12.08 if needed.

### 2.7 `ship.someField = x`: safe, server-only, not networked

How it works (`SP src/scriptInterfaceMagic.h:184-221`):

- An engine object in Lua is a **plain table** (`__ptr` userdata plus a sandbox metatable).
- That table is cached in the **registry** under the C++ pointer. Every script, and every later call such as `getPlayerShip(1)`, gets **the same table**.
- So `ship.sonar_active = true` is a normal `rawset` on that table. It persists, and comms scripts and sub-scripts see it. Upstream relies on this: `scripts/comms_ship.lua:18-19` stores `comms_target.comms_data`.

Rules:

1. **Server-only and not replicated.** Only C++ members registered with `registerMemberReplication` reach clients (e.g. `radar_trace`, `EE src/spaceObjects/spaceship.cpp:531`). Clients run no scenario Lua at all.
2. **Prefix your fields** (`sonar_...`, or one sub-table `ship.sonar = {...}`). A field **shadows methods** because the table is checked before `__index`, so `ship.isValid = true` or `ship.typeName = ...` breaks the object for every script.
3. The fields stay readable after the object is destroyed. The registry entry is dropped (`SP src/scriptInterface.cpp:523-557`), but your own references keep the table alive.

---

## 3. Object API

### 3.1 Finding functions

- Generate the reference: `python3 compile_script_docs.py /tmp/script_reference.html` (run from `src-EmptyEpsilon`; also built by CMake, `EE CMakeLists.txt:625-631`). Tested: it works, with a few harmless "Failed to find parameters" lines. It is generated from the `///` comments above each registration.
- Search the C++ directly. `grep -rn "REGISTER_SCRIPT_CLASS_FUNCTION(PlayerSpaceship" src/` gives the method list, and `grep -rn "REGISTER_SCRIPT_FUNCTION" src/` the globals. The C++ signature tells you argument types: a `std::optional<int>` argument is optional, and `ECrewPosition` is a string.
- Class hierarchy (the `REGISTER_SCRIPT_SUBCLASS(T, BASE)` lines): `SpaceObject` > `ShipTemplateBasedObject` > `SpaceShip` > `CpuShip` / `PlayerSpaceship`. **Custom buttons and info exist only on `PlayerSpaceship`.**

### 3.2 Chaining

Every C++ method returning `void` returns **self** to Lua (`SP src/scriptInterfaceMagic.h:448-453`), hence `CpuShip():setTemplate("X"):setPosition(0, 0):setFaction("Kraylor")`. Getters break the chain.

### 3.3 Destroyed objects and `isValid()`

- Methods called **on** a destroyed object are **silent no-ops** (`SP src/scriptInterfaceMagic.h:493-503`). Setters return self and getters return **nothing**. So `local x, y = deadShip:getPosition()` gives `nil, nil`, and the error surfaces later as "attempt to perform arithmetic on a nil value".
- Passing a destroyed object **as an argument** raises an error: "Object expected, got destroyed object" (`:166-172`), e.g. `ship:isFriendly(deadShip)` (`isFriendly(P<SpaceObject>)`, `EE src/spaceObjects/spaceObject.h:234`).
- Rule: every object reference that survives a frame (lists, upvalues, fields) gets `obj:isValid()` before use, and dead entries are **removed** from your lists. `isValid` is safe on dead objects (`:569-575`).
- Use `onDestroyed(fn)` (`SpaceObject`, `EE src/spaceObjects/spaceObject.cpp:228`) or `onDestruction(fn)` (`ShipTemplateBasedObject`, `EE src/spaceObjects/shipTemplateBasedObject.cpp:180`) for cleanup hooks.

### 3.4 Spatial queries

- `getObjectsInRadius(x, y, r)` returns every `SpaceObject` within the circle, unsorted, of every type (`EE src/gameGlobalInfo.cpp:475-495`). Filter on `obj.typeName` (a field, not a method: `SP src/scriptInterfaceMagic.h:635`).
- `obj:getObjectsInRange(r)` is the same query around an object.
- `getAllObjects()` and `getActivePlayerShips()` (no gaps, `:453-470`) cover the rest. Prefer them to keeping your own lists in sync when the GM can delete things.

### 3.5 Sound

`playSoundFile("sfx/x.wav")` plays **on the server machine only** (`EE src/gameGlobalInfo.cpp:636-657`: "The sound is played only on the server, and not on any clients"). A file named `x.<lang>.wav` overrides it if present. For one ship's crew use `ship:playSoundOnMainScreen("sfx/x.wav", volume)` (volume 0 to 100): it plays on that ship's main screen and Single Pilot. The sea, engines and sonar pings are played by C++ (`src/screenComponents/impulseSound.cpp`).

### 3.6 Custom ship functions

These are on `PlayerSpaceship` only (`EE src/spaceObjects/playerSpaceship.cpp:140-172`):

| Function | Notes |
|---|---|
| `addCustomButton(position, name, caption, fn[, order])` | |
| `addCustomInfo(position, name, caption[, order])` | |
| `addCustomMessage(position, name, caption)` | |
| `addCustomMessageWithCallback(position, name, caption, fn)` | |
| `removeCustom(name)` | Removes **every** entry with that name, on **all stations**. |

Pitfalls:

- `position` is case-insensitive: `helms`, `weapons`, `engineering`, `science`, `relay`, `tactical`, `engineering+`, `operations`, `single`, `damagecontrol`, `powermanagement`, `database`, `altrelay`, `commsonly`, `shiplog`. Anything else raises a Lua error (`EE src/playerInfo.cpp:296-339`).
- **`name` is ship-global, not per station.** Each `add*` first calls `removeCustom(name)` (`:1200`, `:1214`, `:1227`, `:1239`), so adding the same name to a second station **removes it from the first**. Suffix the station: `name .. "_" .. station`, as upstream's `utils_customElements.lua:103` did (removed in the cleanup).
- To refresh a caption, re-adding under the same name is the update idiom.
- The button callback runs on the server when a client clicks (`:1840-1858`). Errors in it are logged as "Callback function error" and swallowed (`SP src/scriptInterface.cpp:609`).

### 3.7 Radar traces

- `ship:setRadarTrace("file.png")` loads `resources/radar/file.png` (`EE src/spaceObjects/spaceship.h:502`). It **is** replicated, and it is **one value for all viewers**.
- `SpaceShip::drawOnRadar` **ignores it for unscanned contacts**. For any viewer whose faction has the ship at `NotScanned` or `FriendOrFoeIdentified`, it draws `radar/ship.png` (`EE src/spaceObjects/spaceship.cpp:901-906`). Custom traces on hostile ships only show after a scan, or after `ship:setScannedByFaction("Human Navy", true)` (`EE src/spaceObjects/spaceObject.cpp:219`).
- `Artifact` has `setRadarTraceIcon`, `setRadarTraceScale` and `setRadarTraceColor` (`EE src/spaceObjects/artifact.cpp:51-61`), which are drawn **regardless of scan state** (`:98-111`). It is the best pure-Lua stand-in for a GM-spawned sea monster on the existing radar. A 3D model doesn't matter without a viewscreen.

### 3.8 What Lua cannot do (move to C++)

- **Per-observer anything:** visibility, icon, colour or sound per viewing ship or station. All replicated state is global.
- **Custom drawing:** no rotating sweep, no new radar layers, no new screens or widgets. `addCustom*` gives you buttons, text and dismissable messages only.
- **Client-side audio.**
- **Hiding built-in tabs and controls**, or changing what a station screen shows.
- **New object types** with custom radar rendering. A Lua "monster" must be an existing class (`Artifact`, `CpuShip`, ...).
- **Anything per frame on clients.** Lua runs only on the server.

So: the sonar *display* (sweep, blips, hostile colouring, monster blips) is C++. Lua can keep owning the *rules* (who pinged, ranges, timers, GM spawning) if C++ exposes a few `REGISTER_SCRIPT_CLASS_FUNCTION` hooks, e.g. `setSonarSignature`. Agree that split with the C++ guide owner.

---

## 4. Pitfalls vs WoW

- **No frames or event bus.** The entry points are:
  - `init()` once and `update(delta)` every frame
  - per-object callbacks: `onDestroyed`, `onDestruction`, `onTakingDamage`, `Artifact:onPickUp` / `onCollision`, `ScanProbe:onArrival`, `WormHole:onTeleportation`, `PlayerSpaceship:onProbeLaunch` (`grep "REGISTER_SCRIPT_CLASS_FUNCTION(\w*, on" src`)
  - `onNewPlayerShip`, `onGMClick`
  - button, comms and GM callbacks

  There is no `RegisterEvent` and no `OnUpdate` per widget: the single `update` is your `OnUpdate`. There is also no `C_Timer`. Run timers by counting down `delta` (and they pause with the game).
- **Only the first `update` wins.** `update` is a global looked up by name (`SP src/scriptInterface.cpp:491`). A module that defines `update` overwrites the scenario's. Modules expose `updateX(delta)` and the scenario calls them.
- **Errors don't stop the scenario. They repeat.** Errors in `update` are logged ("LUA: update: ...") and `update` is called again next frame (`SP src/scriptInterface.cpp:500-505`), so a bug spams the log about 60 times a second while the rest of that frame's `update` is skipped. An `init` error aborts the rest of `init` but the game runs on half-initialised (`:270-282`). Callback errors are swallowed (`:609`). Only startup scripts (templates, `model_data`, `factionInfo`, `science_db`) are fatal: `exit(1)` at `EE src/main.cpp:359-363` and `EE src/gameGlobalInfo.cpp:242,248`. **Watch the log.**
- **Server-only.** `getPlayerShip(-2)` ("my ship") is meaningless in scenario code. All player-visible state must go through replicated engine calls.
- **Localisation:**
  - Use `_("context", "text")` (`EE src/script.cpp:90-110`). The first argument is the **context**, as in `_("buttonGM", ...)` in upstream.
  - `.po` files load per script (`locale/<script>.<lang>.po`).
  - Use `string.format` or `:format` placeholders, not concatenation, for translatable sentences.
  - For a single-language LARP this is optional; if you skip it, skip it consistently.
- **Globals are per-script, but `require` merges.** Required modules share the scenario's environment, so a global helper name in one module can silently replace another's. Keep helpers `local`, and forward-declare with `local refreshButtons` before use when they recurse.

---

## 5. Review: `sonar_system.lua` and `scenario_10_empty.lua`

**Status 2026-12-17:** all findings below are fixed. `sonar_system.lua` was rewritten, and the test scenario moved to `scenario_90_submarine.lua`, with upstream's `scenario_10_empty.lua` restored. Kept for the reasoning.

luacheck output with the config above: `sonar_system.lua` 7 warnings, `scenario_10_empty.lua` 15. Not run under luac 5.3 (not installed).

### Bugs and design limits

1. **Header usage is wrong.** It says `require("sonar_system")` (`sonar_system.lua:45`), but EE needs `"sonar_system.lua"` (2.2). The scenario does it right.
2. **The icon fade is never visible on hostile subs.** Unscanned contacts always draw `radar/ship.png` (`spaceship.cpp:901-906`). With `setCanScan(false)`, as the header recommends, nobody ever scans, so `setRadarTrace` frames only show to factions that already have the ship scanned. Fix in Lua: `setScannedByFaction(observerFaction, true)` at enrol time. Fix properly in C++ sonar. (Since retired: `GuiSonarView` draws echoes, and the icon frames are deleted.)
3. **Multi-station alerts collide.** `addCustomInfo(station, "active_contact_" .. i, ...)` (`:179`) and `"passive_contact"` (`:220`) reuse one name per station. `addCustom*` removes the same name first (3.6), so with `SONAR_STATIONS = {"Science", "Helms", "Weapons"}` only the last station keeps the info lines. The two toggle buttons (`:141-157`) have the same bug. Use `name .. "_" .. station` and remove per station.
4. **Sound was server-only** (fixed 2026-12-18: `impulseSound.cpp` plays each crew its own and others' pings). `playSoundFile` (`:190`, `:217`) played on the server PC whichever ship pinged.
5. **`PlayerSpaceship` only.** `enableSonarSystem(cpuShip)` errors at `addCustomButton`. Also, a non-player ship being pinged with `passive_active` would error at `other:addCustomInfo` (`:221`) inside `update`, repeated every ping. Guard with `ship.typeName == "PlayerSpaceship"`, or split listener and UI.
6. **Double enrolment.** Calling `enableSonarSystem` twice inserts the ship twice (`:135`), so it pings twice and its timers decay twice as fast. This becomes likely as soon as you also enrol from `onNewPlayerShip` (2.6). Guard with `if ship.sonar_enabled then return end`.
7. **`sonarShips` is never pruned.** Destroyed ships stay forever. They are skipped by the `isValid` checks, so this isn't a crash, but GM "Delete unselected" or `cleanup()` leaves dead entries. Remove them when `not ship:isValid()`.
8. **Ships from the crew ship-selection screen are never enrolled.** The scenario's `onNewPlayerShip` only prints (`scenario_10_empty.lua:75-82`).
9. **`require` re-runs the file on every call** (2.2). A second `require` from another module resets `sonarShips` and orphans every enrolled ship.

### Standard violations

10. **Cyclomatic complexity:** `pingSonar` is 13 and `updateSonar` is 14 (limit 10). Split them into `collectActiveContacts`, `notifyPassiveListeners`, `decayContacts` and `decayPassiveAlert`.
11. **Globals:** `refreshSonarButtons` is global (`:139`) but should be `local` and forward-declared. In the scenario, `PlayerSub`, `NPCSub` and `cleanup` are globals and should be locals. Export only `enableSonarSystem` and `updateSonar`, or `return` a module table.
12. **Non-word identifiers:** `c` (`:176`, `:268`), `t` (`:238`), `a`/`b`/`ax`/`ay`/`bx`/`by` (`:168-171`), `fx`/`fy`/`tx`/`ty` (`:161-163`).
13. **Unused loop variable:** `station` (`:291`). The loop calls `removeCustom` N times for nothing. It becomes correct once names carry the station suffix (#3).
14. **Mixed indentation:** tabs at `:189-191` and `:216-218`, and `scenario_10_empty.lua:71`; whitespace-only line at `scenario_10_empty.lua:9`; `init` body not indented (`:10-15`).
15. **Re-implemented utils:** `bearingBetween` and `distanceBetween` (`:160-172`) duplicate `utils.lua`'s `angleHeading` and `distance`, and the maths agrees. Note that `math.atan(dy, dx)` gives wrong bearings if anyone tests it under a 5.1 interpreter.
16. **Comments:** the 70-line header block narrates and includes chat notes and per-ship usage. Trim it to a 1-4 line WHY plus usage. Several inline comments restate the code (`-- 5`, `-- Active ping timers.`).
17. **Undocumented coupling:** `ship.playSonarSound` is set by the scenario (`scenario_10_empty.lua:14`) and read by the module (`:189`, `:216`) but documented nowhere. Make it an `enableSonarSystem` option, with a `sonar_` prefix.
18. **Upstream file edited:** `scenario_10_empty.lua` is upstream's "Empty space". Copy it to a new `scenario_9x_submarine.lua` with its own header. That keeps upstream's file clean and lets upstream lines keep their style (`idx`, `n` loop variables there are not ours to fix).

### Fine as is

- `ship.sonar_*` fields: safe per 2.7, and the names are prefixed.
- `isValid()` checks: present wherever stored ships are used.
- Two-argument `math.atan`: correct on 5.3.
- Strings: integers from `math.floor` print without ".0".
