# Creatures: shapes, sizes, sounds and behaviour

A creature's radar trace image is its shape. The same picture is the creature's icon on the GM map, its body on the sonar, and the shadow it casts on the sea floor. Ships work the same way, using their own radar traces.

## Drawing one

- **Size:** a square PNG; 32 x 32 is what the radar traces use. The sonar draws it from a 32 x 32 grid and casts the shadow from a 12 x 12 one, so details smaller than about 3 pixels have no shadow of their own.
- **Facing:** the head points **right**. The image is turned with the creature, so the right edge is the way it swims.
- **Straight:** draw the body straight. While a creature swims, the sonar bends it in a wave from head to tail, stronger the faster it goes, caught in a new bend each ping. A stopped or frozen creature lies straight.
- **Scale:** the image spans the creature's diameter (twice its model radius, see below). Fill the square, with a pixel or two of margin.
- **Brightness is thickness:** white is a thick body, grey is something thin (a fin, a wing or a tentacle), and black or transparent is open water. Thin parts cast short, faint shadows; a thick body casts a long one. About 150 grey suits a fin and 70 to 90 a tentacle. Below about 20 counts as nothing.
- **Background:** white on transparent (like the existing traces) or white on black both work. The sonar uses brightness times alpha.
- **Where:** `resources/radar/`. The file name chooses the sonar look (next section).

The starter kit in `resources/radar/`: `creature_fish`, `creature_shark`, `creature_kraken`, `creature_tentacle`, `creature_leviathan`, `creature_eel`, `creature_manta`, `creature_jellyfish` and `creature_whale`. All but the eel are used by a creature in the game. The kraken is a giant squid: a pointed mantle with tail fins and a head with eyes, no arms; `creature_tentacle` is the tip of one of its arms (see "The kraken" below). The script that drew them isn't in the repo. Draw new ones in any paint program.

## The looks

The start of the file name picks how the sonar draws the body on top of the shared shape and shadow:

| Name starts with | Look |
|---|---|
| `creature_fish` | a few bright sparks per fish in the picture; no shadow |
| `creature_leviathan` | the shape blurred past its outline |
| `creature_tentacle` | a kraken's arm tip: the plain shape, plus the arm reaching back to the nearest kraken body |
| any other `creature_` name | the plain shape |

Any other name (a ship's trace) is drawn as a normal sonar contact with the same shape and shadow. Whatever the look, a creature's picture is fixed when the ping ring passes it and stays as it is until the next ping reaches it.

## Changing a creature's size

A creature's size is in `scripts/model_data_customFrontier.lua`, in the `CREATURES` list. The **radius** is the size on sonar; the picture is stretched to fit. The **box** (length, width) is what a sub or torpedo hits, so keep it around the body in the picture. Without a box, the creature is hit as a circle of its radius.

| Creature | Name in the list | Radius |
|---|---|---|
| Player sub, to compare | (`testsub`, higher up in the file) | 140 |
| Kraken's arm tip | `creature_tentacle` | 80 |
| Jellyfish | `creature_jellyfish` | 140 |
| Whale | `creature_whale` | 140 |
| Fish school | `creature_fish` | 150 |
| Shark | `creature_shark` | 150 |
| Manta ray | `creature_manta` | 150 |
| Leviathan | `creature_leviathan` | 500 |
| Kraken's body | `creature_kraken` | 450 |

The radius is half the creature's width, so the leviathan is 1000 across, about 3.5 times the sub. To make it half as big, halve all three numbers: `creature_leviathan = {radius = 250, box = {450, 125}}`.

- **Restart** the game after saving. Make the same change on every computer that plays.
- **Nothing else to change:** ramming, visits and the electrified hull measure from the edge of the creature, so they follow its size.
- **The kraken is harder:** its arms use distances in `scripts/creatures.lua` (`GUARD_DISTANCE`, `TUCK_DISTANCE`) that were chosen for a body of 450. Change those too.

## What they do

| Creature | Speed (a sub does 60) | Hull, in large torpedoes | By itself | When hostile |
|---|---|---|---|---|
| Fish school | 50 | 1 | wanders | never hostile |
| Shark | 80 | 1 | wanders | rams |
| Leviathan | 30 | 6 | wanders | rams |
| Kraken | 40 | 3 | lies in wait; wanders if its order is Roaming, as when you create one | rams, and so do its arms |
| Jellyfish | 15 | 1 | drifts with the water, and is carried along in the wake of whatever moves past it | never hostile |
| Manta ray | 75 | 2 | wanders, and visits | never hostile |
| Whale | 80 | 4 | wanders, and visits with a call | never hostile |

- **Neutral by default.** A creature never attacks by itself. To make one attack, select it and press "Creatures: fight", or give it the "Hostile" faction. To make it stop, give it the "Creatures" faction, or press flight or freeze.
- **Hunting:** a hostile creature goes for the nearest player sub within 3000 (`HUNT_RANGE`) and gives up once the sub is 4000 away (`LOSE_RANGE`). With a right-click on a sub or another ship it goes for that one, at any distance. It leaves stations alone.
- **No bumping by accident:** only a creature that is hostile can bump into a sub. Any other one swims over or under it. A player sub can ram any creature by driving into it.
- **Ramming** is the only attack: it charges, hits with a thud, swims off and charges again. A hit does 1% of the sub's full hull, and also damages one random system a little if the game has system damage on.
- **Ram damage per creature:** select one or more creatures that can ram, and two buttons appear at the bottom of your button list: "Ram 1%: more" and "Ram 1%: less". The number is the current value ("1-5%" if the selected ones differ). Selecting a kraken's body changes its arms too. The value for new creatures is `RAM_PERCENT`.
- **Shot while neutral:** it flees until no sub is within 6 km, stays neutral, and settles down where it ended up. A kraken flees as a whole, also when it loses an arm.
- **Home:** a creature wanders within 1500 of its home: where it was put, dragged or sent to.
- **Visits:** a manta or whale that gets a sub within 1500 swims beside it for 40 seconds (or circles it, if it lies still) and goes home. It comes again after 3 minutes at the earliest.
- **Never backwards:** creatures have no reverse speed (the last number of `setSpeed` is 0); they swim around in a curve. The one exception is the body of a fleeing kraken.
- **Electrified hull:** every creature within 300 of the sub, or within 80 of touching it, turns neutral and flees.
- **Standing still:** use "Creatures: freeze". After EE's own Idle order most creatures start wandering again.

Where a name is in `CAPITALS`, it is a number at the top of `scripts/creatures.lua`.

## The whale

On the sonar a whale is easily taken for a submarine: it is as long and as wide, and it doesn't bend while it swims. Only small signs give it away: the fluke at its tail, its flippers, and the way it moves. It comes to the sub, swims beside it, sings once it is close, and leaves again. When you redraw `creature_whale.png`, keep the body as large as the hull in `sub.png`.

- **Keep the sizes alike:** a whale that is much larger than the sub (`testsub`) is easy to recognise.
- **Single Pilot** names every contact by itself, so the whale fools nobody there.

## Sounds

They are in `resources/sfx/customFrontier/`. The ram, kraken and leviathan sounds are made from real recordings; the others are placeholders. To replace one, put your own file there under the same name.

| File | When |
|---|---|
| `creature-ram.wav`, `creature-ram-2.wav` to `-5.wav` | a creature hits the sub: the five take turns |
| `creature-<name>-passive.wav` | now and then while one is within 2500; for the manta also when a visit starts. The whale only sings beside the sub it visits |
| `creature-<name>-attack.wav` | while a hostile one is hunting within 1200. The kraken has three more, `-attack-2.wav` to `-attack-4.wav`, and the four take turns |
| `creature-<name>-death.wav` | one that is not hostile is killed |

| Name | passive | attack | death |
|---|---|---|---|
| `shark`, `kraken`, `leviathan` | yes | yes | yes |
| `fish`, `manta`, `whale` | yes | - | yes |
| `jellyfish` | - | - | yes |

The dying sound is meant to make the crew feel bad. The sub that fired the torpedo hears it in full at any distance, other subs within 5000 hear it softer. A hostile creature dies without it, and so does a creature that you delete. Losing an arm doesn't play it either, only the kraken's body does.

## A new creature template

Add it to `scripts/shiptemplates/customFrontier_Creatures.lua` with the `creatureTemplate` helper there. For example, an eel, which already has a picture:

```lua
local eel = creatureTemplate("Eel", _("creature", "Eel"), _("subclass", "Predator"), "creature_eel")
eel:setDescription(_("creature", "Long, thin and fast."))
eel:setHull(20)
eel:setSpeed(70, 25, 40, 0)    -- speed, turning, acceleration, and 0: it can't swim backwards
```

The last argument of `creatureTemplate` names both the model and the radar trace (`<name>.png`). The model only sets the size. Add it in world units to the `CREATURES` list in `scripts/model_data_customFrontier.lua`, e.g. `creature_eel = {radius = 120, box = {218, 30}},`. Don't give it a weapon: creatures ram.

Then, in `scripts/creatures.lua`, add a line to `CREATURE_KINDS`, so that one the GM creates under another faction still becomes a creature. `["Eel"] = {}` is enough for a silent creature that wanders and can be made hostile. The comment above the list explains the options (`peaceful`, `visits`, `drifts`, `lurks`, `sound`). One with a `sound` needs its files: passive, attack (unless it is `peaceful`) and death. With `silent = true` only death.

Spawn it from a scenario with `CpuShip():setTemplate("Eel"):setPosition(x, y)`, or from the GM's Create menu. The GM's "Creatures: fight / flight / freeze" buttons work on it straight away. A creature uses the ship's `onDestruction` callback for its dying sound, so a scenario that sets its own replaces the sound, or is replaced by it.

## The kraken

One monster, nine ships: a body (template "Kraken", trace `creature_kraken`) and 8 arms (template "Kraken tentacle", trace `creature_tentacle`, hidden from the GM's Create list). Each arm has its own AI and hull, rams by itself, and can be torpedoed on its own; losing arms doesn't hurt the body, but when the body dies its arms die with it.

- **Big body:** radius 450 (900 m across, the size in `model_data_customFrontier.lua`), so it reads as a giant squid and is easy to hit. The arms grow from the front of the head (`kraken_mouth` in `sonarContact.h`; change it with the image) and, when idle, fan out ahead of it (`ARM_FAN`). So the back is its weak side, and head-on its arms catch about half of the torpedoes.
- **Weak and imperfect:** an arm swims at 60 (the body 40, a homing torpedo 100 to 400), so it doesn't always get in front of a torpedo. Its hull is `TENTACLE_TORPEDO_HITS` (top of `creatures.lua`, default 1) times a large homing torpedo's 35 damage. While its body is in flight mode, an arm speeds up to `TENTACLE_FLIGHT_SPEED` (120) to keep up, and drops back when the flight ends.
- **Spawning:** `spawnKraken(x, y)` from `creatures.lua` makes the body and its arms. A body made any other way (the GM's Create list, `CpuShip():setTemplate("Kraken")`) grows its arms within a second, once only: a kraken that lost all its arms doesn't grow new ones.
- **Orders:** a mode lasts until the GM gives the creature another order. For an arm, Idle is the exception: its guard and leash swims turn idle when they arrive.
- **Reach:** an arm is attached. It can't get farther than `ARM_LENGTH` (1700) from its body, whatever its mode; a body that swims on drags it along. An arm that reached the limit swims back until it is half as far, then carries on with its mode.
- **Dragging it on the GM map:** drag the body, with or without its arms selected. The arms keep their places beside it and carry on there. An arm dragged by itself stays within reach of the body and swims back to its spot.
- **Fleeing backwards:** like a real squid, a body in flight keeps its head and arms towards the sub and jets away tail first, at `KRAKEN_FLIGHT_SPEED` (80, a sub does 60). If the sub is behind it, it swims off head first while it turns around. Any creature can do this: `setFliesBackwards(true)` on the ship, plus a reverse speed (the second number of `setImpulseMaxSpeed`).
- **Recoil:** in flight (an electrified hull, or the GM button) arms pull straight in to the body, curling past the sub that hurt them if it is in the way, and stay tucked in at `TUCK_DISTANCE` (600) until no sub is within 6 km of the body.
- **Modes per arm:** fight and freeze as for any creature, flight as above, plus guard ("Kraken: guard" button). A GM button pressed with a body selected acts on the body and all its arms; with arms selected, only on those. Turning the body to the "Hostile" faction turns its arms too, so that is how a script makes a whole kraken attack. An arm without a mode drifts about near the body and, when hostile, now and then (3% a second) lashes at a sub within reach: one charge of at most 8 s, one hit. That is the milder attack; with the fight button all arms keep charging at once.
- **Torpedoes:** every 0.25 s each kraken looks for homing torpedoes within 4 km that are aimed at the body or flying straight at it. For every other one, the nearest free arm (no fight, flight or freeze) swims to a point on the torpedo's line, 650 from the body's centre. A torpedo hits the first enemy it touches, so the arm takes the hit. A neutral kraken that loses an arm this way flees, and its arms stop blocking until it is calm again. Arms on guard keep blocking.
- **Guard:** an arm in guard mode with no torpedo to block lines up with the other guards, 200 apart, across the line from the body to the nearest sub, 650 out: a wall the sub must shoot through.
- **Sonar:** each arm is drawn as a chain of tapering discs from the front of the head to its tip, bowed a little and bent by the tip's swim wave. Like the rest of a creature it is decided when the ping ring passes. The client links a tip to the nearest kraken body within 2500, so two krakens touching can swap arms on the sonar.
