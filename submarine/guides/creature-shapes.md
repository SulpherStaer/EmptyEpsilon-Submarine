# Creature shapes

A creature's radar trace image is its shape. The same picture is the creature's icon on the GM map, its body on the sonar, and the shadow it casts on the sea floor. Ships work the same way, using their own radar traces.

## Drawing one

- **Size:** a square PNG; 32 x 32 is what the radar traces use. The sonar reads it as a 12 x 12 grid, so details smaller than about 3 pixels are lost.
- **Facing:** the head points **right**. The image is turned with the creature, so the right edge is the way it swims.
- **Straight:** draw the body straight. While a creature swims, the sonar bends it in a wave from head to tail, stronger the faster it goes, caught in a new bend each ping. A stopped or frozen creature lies straight.
- **Scale:** the image spans the creature's diameter (twice its model radius, see below). Fill the square, with a pixel or two of margin.
- **Brightness is thickness:** white is a thick body, grey is something thin (a fin, a wing or a tentacle), and black or transparent is open water. Thin parts cast short, faint shadows; a thick body casts a long one. About 150 grey suits a fin and 70 to 90 a tentacle. Below about 20 counts as nothing.
- **Background:** white on transparent (like the existing traces) or white on black both work. The sonar uses brightness times alpha.
- **Where:** `resources/radar/`. The file name chooses the sonar look (next section).

The starter kit in `resources/radar/`: `creature_fish`, `creature_shark`, `creature_kraken`, `creature_tentacle`, `creature_leviathan`, `creature_eel`, `creature_manta` and `creature_jellyfish`. The kraken is a giant squid: a pointed mantle with tail fins and a head with eyes, no arms; `creature_tentacle` is the tip of one of its arms (see "The kraken" below). The script that drew them isn't in the repo. Draw new ones in any paint program.

## The looks

The start of the file name picks how the sonar draws the body on top of the shared shape and shadow:

| Name starts with | Look |
|---|---|
| `creature_fish` | a few bright sparks per fish in the picture; no shadow |
| `creature_leviathan` | the shape blurred past its outline, with fading ghosts of earlier pings |
| `creature_tentacle` | a kraken's arm tip: the plain shape, plus the arm reaching back to the nearest kraken body |
| any other `creature_` name | the plain shape |

Any other name (a ship's trace) is drawn as a normal sonar contact with the same shape and shadow. Whatever the look, a creature's picture is fixed when the ping ring passes it and only fades until the next ping.

## Changing a creature's size

A creature's size is its **radius** in `scripts/model_data_customFrontier.lua`, in the `CREATURE_RADII` list. It sets both the size on sonar and the size in collisions. The picture doesn't matter: it is stretched to fit.

| Creature | Name in the list | Radius |
|---|---|---|
| Player sub, to compare | (`testsub`, higher up in the file) | 70 |
| Kraken's arm tip | `creature_tentacle` | 80 |
| Fish school | `creature_fish` | 150 |
| Shark | `creature_shark` | 150 |
| Kraken's body | `creature_kraken` | 450 |
| Leviathan | `creature_leviathan` | 500 |

The radius is half the creature's width, so the leviathan is 1000 across, about 7 times the sub. To make it half as big, change `creature_leviathan = 500` to `creature_leviathan = 250`.

- **Restart** the game after saving. Make the same change on every computer that plays.
- **Bite range:** it is measured from the creature's centre, so it must be larger than the radius. It is the fourth number of `setBeamWeapon` in `scripts/shiptemplates/customFrontier_Creatures.lua` (750 for the leviathan). Lower it along with the radius, or a smaller creature still bites from far away.
- **The kraken is harder:** its arms use distances in `scripts/creatures.lua` (`GUARD_DISTANCE`, `TUCK_DISTANCE`) that were chosen for a body of 450. Change those too.

## A new creature template

Add it to `scripts/shiptemplates/customFrontier_Creatures.lua` with the `creatureTemplate` helper there. For example, a manta ray:

```lua
local manta = creatureTemplate("Manta ray", _("creature", "Manta ray"), _("subclass", "Ray"), "creature_manta")
manta:setDescription(_("creature", "A huge ray gliding along the bottom."))
manta:setHull(80)
manta:setSpeed(45, 6, 20)
manta:setBeamWeapon(0, 60, 0, 350, 5, 8)    -- leave this out for a harmless creature
```

The last argument names both the model and the radar trace (`<name>.png`). The model only sets the size. Add its radius in world units to the creature list in `scripts/model_data_customFrontier.lua`, e.g. `creature_manta = 220` (keep lines under 120 characters; wrap the table if needed). The bite's range must reach past that radius.

Then, in `scripts/creatures.lua`, add the template name to `CREATURE_TEMPLATES` (wrap that line too), so that one the GM creates under another faction still becomes a creature. To make it wander on its own like the fish, add it to `WANDERING_TEMPLATES` too.

Spawn it from a scenario with `CpuShip():setTemplate("Manta ray"):setPosition(x, y)`, or from the GM's Create menu. The GM's "Creatures: fight / flight / freeze" buttons work on it straight away.

## The kraken

One monster, nine ships: a body (template "Kraken", trace `creature_kraken`) and 8 arms (template "Kraken tentacle", trace `creature_tentacle`, hidden from the GM's Create list). Each arm has its own AI, hull and small bite (1 damage every 3 s), and can be torpedoed on its own; losing arms doesn't hurt the body, but when the body dies its arms die with it.

- **Big body (Sil):** radius 450 (900 m across, the size in `model_data_customFrontier.lua`), so it reads as a giant squid and is easy to hit. The arms grow from the front of the head (`kraken_mouth` in `sonarMemory.h`; change it with the image) and, when idle, fan out ahead of it (`ARM_FAN`). So the back is its weak side: in two test runs each, 3 large torpedoes killed it from behind, 3 to 5 from the side, 8 to 10 head-on.
- **Weak and imperfect (Sil):** an arm swims at 60 (the body 40, a homing torpedo 100 to 400), so it doesn't always get in front of a torpedo. Its hull is `TENTACLE_TORPEDO_HITS` (top of `creatures.lua`, default 1) times a large homing torpedo's 35 damage, with no shields. While its body is in flight mode, an arm speeds up to `TENTACLE_FLIGHT_SPEED` (120) to keep up, and drops back when the flight ends.
- **Spawning:** `spawnKraken(x, y)` from `creatures.lua` makes the body and its arms. A body made any other way (the GM's Create list, `CpuShip():setTemplate("Kraken")`) grows its arms within a second, once only: a kraken that lost all its arms doesn't grow new ones.
- **Orders:** a mode lasts until the GM gives the creature another order. For an arm, Idle is the exception: its guard and leash swims turn idle when they arrive.
- **Reach (Sil):** an arm is attached. It can't get farther than `ARM_LENGTH` (1700) from its body, whatever its mode; a body that moves on drags it along. An arm that reached the limit swims back until it is half as far, then carries on with its mode.
- **Fleeing backwards (Sil):** like a real squid, a body in flight keeps its head and arms towards the sub and jets away tail first, at `KRAKEN_FLIGHT_SPEED` (80, a sub does 60). If the sub is behind it, it swims off head first while it turns around. Any creature can do this: `setFliesBackwards(true)` on the ship.
- **Recoil (Sil):** in flight (an electrified hull, or the GM button) arms pull straight in to the body, curling past the sub that hurt them if it is in the way, and stay tucked in at `TUCK_DISTANCE` (600) until no sub is within 6 km of the body.
- **Modes per arm:** fight and freeze as for any creature, flight as above, plus guard ("Kraken: guard" button). A GM button pressed with a body selected acts on the body and all its arms; with arms selected, only on those. Turning the body to the "Hostile" faction turns its arms too. Which subs hostile creatures attack is a GM switch per sub: the "<callsign> <faction>: hunt / safe" buttons, or `setCreaturesHunt(sub, false)` in a scenario. An arm without a mode drifts about near the body and, when hostile, now and then (3% a second) lashes at a sub within reach for 8 s.
- **Torpedoes:** every 0.25 s each kraken looks for homing torpedoes within 4 km that are aimed at the body or flying straight at it. For every other one, the nearest free arm (no fight, flight or freeze) swims to a point on the torpedo's line, 650 from the body's centre. A torpedo hits the first enemy it touches, so the arm takes the hit.
- **Guard:** an arm in guard mode with no torpedo to block lines up with the other guards, 200 apart, across the line from the body to the nearest sub, 650 out: a wall the sub must shoot through.
- **Sonar:** each arm is drawn as a chain of tapering discs from the front of the head to its tip, bowed a little and bent by the tip's swim wave. Like the rest of a creature it is decided when the ping ring passes and then only fades. The client links a tip to the nearest kraken body within 2500, so two krakens touching can swap arms on the sonar.
