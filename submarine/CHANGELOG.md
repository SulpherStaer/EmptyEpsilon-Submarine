# Change log

What changed in each release of the submarine version, newest first. Every computer in a game needs the same release. It leaves out changes to EmptyEpsilon itself.

## 2026.12.19.6

Update every computer in the game, and unzip it into a new, empty folder. Copy your own scenarios and the folder `resources/seabeds` over from the old one.

- Added: the hull creaks when you stress it: after a big change of speed, a long or fast turn, a hit or a bump. Once every few minutes it groans by itself. Not often, and a little different each time.
- Changed: Engineering has a panel with a large COLLISION lamp instead of the small light in the Hull readout. It lights for a moment when you hit a rock, ram something or get rammed.
- Changed: after a ping, the next one has to wait 20 seconds. The Ping button counts down.
- Changed: the automatic active sonar pings every 40 seconds instead of every 12, so Sonar can ping by hand in between.

## 2026.12.19.5

Update every computer in the game, and unzip it into a new, empty folder. Copy your own scenarios and the folder `resources/seabeds` over from the old one.

- Changed: the kraken has a deep, rumbling call, and new sounds when it attacks and dies. Its attack sounds vary.
- Changed: a ram, and hitting a rock, sound like heavy metal from inside the submarine, a little different each time.
- Changed: hitting a rock no longer shows HULL CONTACT or a red flash. You hear it, and an orange light in the Hull readout on Engineering comes on for a moment.
- Added: the big Power and Coolant sliders on Engineering fill up to the level the system has reached.
- Changed: the leviathan has new sounds when it attacks and dies, made from its call.

## 2026.12.19.4

Update every computer in the game, and unzip it into a new, empty folder. Copy your own scenarios and the folder `resources/seabeds` over from the old one.

- Changed: distances are in metres and kilometres instead of "u", and speeds in km/min.
- Changed: another submarine's ping is heard half as far again as it shows, instead of across the whole map: 4.5 km on Wide, 2.25 km on Detailed.
- Changed: submarines have a silent propeller. You hear only your own engine, and passive sonar no longer hears a submarine sail. Pings, hits, walls and shots still give it away.
- Changed: bangs fade with distance. Explosions and scraping along rock are heard up to 9 km away; a torpedo launch, a ram, a bite and the electrified hull up to 4.5 km. The faster you sail, the less far you hear them.
- Added: an explosion is heard too when it hits no submarine, such as a torpedo against a rock.
- Changed: the leviathan calls with "The Bloop", the sound from the deep that puzzled people in 1997. You hear it up to 9 km away, fainter with distance. It is higher or deeper each time.
- Removed: "Silent running" on Single Pilot, because every submarine is silent now. Ping no longer asks first.
- Changed: a school of fish no longer blocks or pushes a submarine; it swims right through.
- Added: a whale's call sometimes sets off the sonar alarm, up to 3 km away.

## 2026.12.19.3

Update every computer in the game, and unzip it into a new, empty folder. Copy your own scenarios and the folder `resources/seabeds` over from the old one.

### Sonar

- Changed: sonar has two ranges instead of three: Detailed is 1.5 km and Wide is 3 km. Enemies look larger, so you see how big they are next to your own submarine.
- Added: while your submarine moves, its engine noise shows Sonar what is close by, without a ping, as a shimmering picture. Contacts come out of the dark bit by bit. The faster you go, the farther this reaches, up to 500 m. A silent submarine gets nothing. Only the Sonar station has this.
- Changed: your own submarine keeps its shape on both ranges. The dot with the line ahead of it is gone.
- Fixed: a kraken's arm came loose from its body on the sonar when it touched your submarine.
- Changed: a kraken's arms have the colour and grain of its body on the sonar, thinner, and taper to a point.
- Changed: within 1 km, the distance gauges on the Sonar station's rim go by 100 m, down to 0.0 when something touches your hull.
- Added: press anywhere on the Sonar station's scope to see the heading to that spot, as on Helms.
- Added: passive sonar hears actions, also from something that lies still: hitting a wall, taking a hit, firing a torpedo or decoy, laying a mine, and electrifying the hull. Your own are heard by others too.
- Changed: Identify shows a magnified piece of the sonar picture, rocks and all. You have to find the contact in it and draw around its shape.
- Changed: the thin circles on the scope are 500 m apart on Detailed and 1 km apart on Wide.
- Fixed: after a script changed the seabed (`seabedSeed`), the sonar kept showing parts of the old one.
- Changed: pings on different ranges blend into one seabed picture, without dark circles where they meet. The seabed no longer gets darker towards the edge of a ping.

## 2026.12.19.2

Update every computer in the game, and unzip it into a new, empty folder. Copy your own scenarios and the folder `resources/seabeds` over from the old one. If you use the old folder anyway, delete `keybindings.json`, or the old key settings stay and clash with the new keys. It is in the game folder on Windows, and in `~/.emptyepsilon` on Linux. This resets keys you changed yourself.

### Look

- Changed: every station and menu has a steel hull behind it, in the station's colour, and every sonar scope sits in a bolted steel ring. Buttons and panels match. The picture is `resources/gui/background/hull.png`; it replaces `crosses.png`.
- Changed: the 3D views show dark water instead of stars.
- Removed: pictures, fonts and sounds that nothing in the game used.

### Sonar

- Changed: Sonar's scope is in the middle of the screen.
- Changed: on Sonar, what passive sonar hears is a small gauge on the steel ring, with a pointer. The colour list is a steel plate with lamps, on every station that has one.
- Changed: a ping on a longer range leaves the sharp picture of a shorter range as it is and fills in around it. Where the seabed looks clearly different now, the new ping replaces it.
- Fixed: a ping no longer stops the one before it. Every ping sends its own ring, also when you click fast.
- Changed: on the Medium and Long ranges your own submarine is a dot with a line that points ahead. On Short it keeps its shape.

### Weapons

- Added: decoys, launched from a torpedo tube. A torpedo that comes near an enemy decoy goes for it. The submarine carries 6.
- Changed: "Lock" on Weapons is under the range selector. With it off, you aim with a slider on the steel ring.
- Changed: keys 1, 2 and 3 select torpedo, mine and decoy.
- Changed: computer-steered subs no longer fire at a target behind rock.

### Single Pilot

- Changed: "Lock" on Single Pilot is called "Auto aim" and is above the torpedo controls.
- Changed: "Silent running" on Single Pilot also switches Active Sonar off, if Sonar left it on. While it is on, Ping asks before it gives you away: press it again to ping.

### Engineering

- Changed: keys 1 to 5 select the five systems, from top to bottom.

### Menus and settings

- Fixed: starting a server crashed when another one already runs on that computer. The menu now shows a message. A server without a window stops, with an error in the log.
- Changed: the key settings and options use the names Sonar, Navigation and Propulsion, like the stations. The scan keys are under Operations, the only station that uses them.
- Changed: the key settings and Tweak say "torpedo" instead of "missile".
- Removed: the option "Weapons Radar Lock". It did nothing.
- Removed: the space database. The Database station is empty unless a scenario adds pages.

### Game master

- Removed: the space factions. Left are Neutral, Navy, Enemy navy, Creatures and Hostile. In scripts they keep their names: "Independent", "Human Navy", "Kraylor", "Creatures" and "Hostile".
- Changed: a supply drop gives torpedoes, decoys and energy.
- Changed: asteroids have no 3D model. They still show on sonar and on the map.
- Changed: the Lua console uses the Atkinson Hyperlegible font.
- Removed: nebulas, warp jammers and `VisualAsteroid`. A script that places one stops with an error.
- Removed: warp and jump drives, beams, shields, hacking, combat maneuvers, and the EMP, nuke and HVLI torpedoes, on every screen and in Tweak.
- Changed: a scan takes 6 seconds and has no minigame.

### Scripts

- Added: `script_reference.html` in the zip, a page with every script function.
- Removed: every function for those. These stop a script with an error:
  - names with `Beam`, `Shield`, `Warp`, `Jump`, `Hack` or `Frequency` in them, for example `setBeamWeapon`, `setShields`, `getShieldLevel`, `setWarpDrive`, `setJumpDrive` and `setCanHack`
  - `setCloaking`, `setCombatManeuver`, `setCanCombatManeuver`, `getCanCombatManeuver` and `commandCombatManeuverBoost`
  - `getScanningComplexity`, `scanningComplexity` and `scanningChannelDepth`
  - the `BeamEffect`, `EMPMissile`, `Nuke` and `HVLI` objects
- Removed: outdated functions. A script that calls one stops with an error:
  - `isScanned`, `isFullyScanned` and `isFriendOrFoeIdentified`: use the same name with `By` or `ByFaction` after it
  - `setShipTemplate` (use `setTemplate`) and `addEngineEmitor` (use `addEngineEmitter`)
  - `getScenarioVariation` (use `getScenarioSetting`) and `onPickup` of an artifact (use `onPickUp`)
- Removed: `Variation[...]` in a scenario's first lines, and the second argument of `setScenario()`. Use `Setting[...]`.
- Removed: the name `player` in comms scripts. Use `comms_source`.
- Removed: the system names `"beamweapons"`, `"warp"`, `"jumpdrive"`, `"frontshield"` and `"rearshield"`, the weapon names `"EMP"`, `"Nuke"` and `"HVLI"`, and the damage type `"emp"`. A script that uses one gets no error: the system and weapon calls do nothing, and the damage counts as `"energy"`.
- Changed: `setScanningParameters()` only sets whether an object can be scanned: it can if either value is above 0.
- Fixed: `commandSetSystemPowerRequest()` and `commandSetSystemCoolantRequest()` with an unknown system name changed memory outside the list of systems.
- Removed: control of DMX and Philips Hue lights. The game no longer reads `hardware.ini`.
- Fixed: `mergeTables()` stopped with an error when one table had a table where the other had a plain value.
- Fixed: `placeRandomObjects()` put the area in the wrong place when its width and height differ.
- Fixed: `sectorToXY()` gave a place far to the south for sectors from "aa" to "az" in small letters, which are in the north.
- Fixed: a sub with the order `orderFlyFormation()` sailed on at full speed when it had to turn left. It now waits until it has turned.
- Fixed: a sub with the AI "fighter" aimed every torpedo as if it came from its first tube.
- Changed: `require("perlin_noise.lua")` returns the generator instead of making a global `perlin`.
- Removed: the frequency and system that `takeDamage()` took after the position. It ignores them.

## 2026.12.19.1

### Sonar

- Added: Sonar identifies a new contact by drawing a rough line around its shape ("Identify"). After that it can get a type and a name.
- Added: a small list of the type colours on every sonar screen except Navigation.
- Changed: a new contact has no colour or outline until it is identified, so it can blend in with the seabed.
- Changed: everything is drawn at its true size on every range, and hulls match their pictures.
- Changed: your own submarine is in the middle of every scope, at its true size and in that screen's colour.
- Changed: each station picks its own range. The picture still only updates when Sonar pings.
- Changed: passive sonar shows arrows with a distance on the edge of the scope, instead of text.
- Changed: a contact can be tapped anywhere on its shape.

### Ramming and creatures

- Added: steering into something rams it, with damage and a thud. What you push moves along on the scope.
- Changed: calm creatures no longer bump into subs, and fish never attack.
- Changed: the submarine and the whale are bigger. Turning away from a torpedo late no longer always saves you.

### Other stations

- Changed: Weapons can aim at every contact, also one that is not identified.
- Removed: reputation, callsign and faction on Navigation.

### Game master

- Added: "Edit map", with tools to draw, erase, move, bend, copy and delete walls, and undo. It replaces the "Seabed:" buttons.
- Added: three kinds of wall: one that blocks, a low one and a gentle hill that subs can pass over.
- Changed: scattering rocks shows where they will go before you click.
- Changed: map icons stay big enough to click when zoomed out.
- Changed: the random seabed never blocks a sub. Only walls that you add do.
- Removed: the "Showboat" and seabed test scenarios.

## 2026.12.18.6

- Changed: the credits on the start screen. The rest is the same as 2026.12.18.5.

## 2026.12.18.5

### Sonar

- Added: Sonar labels contacts as Creature, Vehicle, Structure or Mine, and every station sees the label.
- Changed: marks no longer fade. They stay until a newer ping sweeps that spot.
- Changed: only Sonar can ping or switch on active sonar. Single Pilot pings for itself.
- Changed: passive sonar is shown as text.

### Other stations

- Added: a red ring around a mine on Helms, showing its trigger range.
- Changed: Navigation shows your sub, the terrain, your own bases and the waypoints, and no other ships.
- Changed: the main screen shows the sonar picture with heading, speed and waypoint numbers.
- Changed: Single Pilot has the same torpedo controls as Weapons.

### Creatures

- Added: jellyfish, manta ray and whale. On sonar the whale looks like a submarine.
- Changed: creatures stay neutral until the GM makes them fight, and ramming is their only attack. The GM can set the damage.
- Changed: the leviathan is smaller.
- Fixed: creatures swimming backwards. A fleeing kraken still does.

### Game master

- Added: wreck, container, base, base entrance and pipeline in the Create list.
- Added: selecting, copying, pasting and deleting a wall.
- Added: saving the seabed as a picture, and opening one.
- Changed: "Copy scenario" copies the seabed too.
- Changed: mines react to subs, not to creatures, and can be shot.
- Fixed: a sub or creature placed inside rock moves to open water.

## 2026.12.18.4

- Added: the GM can draw walls, scatter rocks and undo.
- Changed: the hull charger needs 150% power from Engineering.
- Changed: torpedoes do 35 damage instead of 70, so a sub takes 3 hits.
- Changed: the main screen opens on the instruments, with a countdown for each running torpedo.
- Changed: walls also stop creatures and computer-controlled subs, and torpedoes blow up against them.

## 2026.12.18.3

- Added: the electrified hull ("Hull Charger"), which destroys torpedoes nearby and scares creatures off.
- Added: a warning on the scopes for a torpedo that is homing on you.
- Added: your own torpedoes and their path on every scope.
- Added: a map with height lines for Relay and the GM.
- Added: underwater sounds: the sea, engines, pings and creatures.
- Changed: creatures leave subs alone until the GM makes them hostile.
- Changed: the kraken is a giant squid, 900 m across, with weaker bites.
- Changed: walls stop your sub, without damage.
- Changed: Single Pilot can run a whole sub alone, for the enemy side.

## 2026.12.18.2

- Removed: the space scenarios, tutorials, ships, stations, planets, black holes, wormholes and music.
- Removed: every language except English, and the Discord and Steam links.
- The download went from 276 MB to 55 MB.

## 2026.12.18

First release, based on EmptyEpsilon 2024.12.08.

- Added: a scanning sonar picture with seabed and shadows, in three ranges: 2, 6 and 18 km.
- Added: passive sonar, which hears subs and creatures that move.
- Added: rock blocks sonar, so subs can hide behind it.
- Added: colour themes for the stations: amber, red and sea-green.
- Added: fish school, shark, kraken and leviathan, with GM buttons for fight, flight and freeze.
- Added: a guide for making your own creatures.
