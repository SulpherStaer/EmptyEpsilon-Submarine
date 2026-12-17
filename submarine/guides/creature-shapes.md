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

The starter kit in `resources/radar/`: `creature_fish`, `creature_shark`, `creature_kraken`, `creature_leviathan`, `creature_eel`, `creature_manta` and `creature_jellyfish`. The kraken is its mantle and head only (its arms are planned as separate ships, see `submarine/NEXT.md`). The script that drew them isn't in the repo. Draw new ones in any paint program.

## The looks

The start of the file name picks how the sonar draws the body on top of the shared shape and shadow:

| Name starts with | Look |
|---|---|
| `creature_fish` | a few bright sparks per fish in the picture; no shadow |
| `creature_leviathan` | the shape blurred past its outline, with fading ghosts of earlier pings |
| any other `creature_` name | the plain shape |

Any other name (a ship's trace) is drawn as a normal sonar contact with the same shape and shadow. Whatever the look, a creature's picture is fixed when the ping ring passes it and only fades until the next ping.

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
