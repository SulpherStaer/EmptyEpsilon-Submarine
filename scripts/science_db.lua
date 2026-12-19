-- The field guide: what the crew can look up about creatures, structures, weapons and the sonar. It shows on the
-- "Field guide" station and behind the button on Sonar, sorted by name.
-- A new page: page(chapter, name, picture, facts, text). The picture is a file in
-- resources/, or nil; a shape from resources/radar/ is drawn as the scope shows it. The facts are pairs
-- of a short word and a short value. Their sources: the templates in scripts/shiptemplates/ (hull, speed) and creatures.lua.

local function page(chapter, name, picture, facts, text)
    local entry = chapter:addEntry(name):setLongDescription(text)
    if picture then
        entry:setImage(picture)
    end
    for index = 1, #facts do
        entry:addKeyValue(facts[index][1], facts[index][2])
    end
end

local DANGER = _("guide", "Danger")
local SPEED = _("guide", "Speed")
local TORPEDOES = _("guide", "Torpedoes")     -- how many large ones sink it
local FASTER = _("guide", "Faster than you")
local SLOWER = _("guide", "Slower than you")
local HARMLESS = _("guide", "Harmless")
local RAMS = _("guide", "Rams when angry")
local CANNOT_SINK = _("guide", "No effect")

local creatures = ScienceDatabase():setName(_("guide", "Creatures"))
creatures:setLongDescription(_("guide", [[Most of what lives down here wants nothing from you. Look twice before you call something hostile: Weapons will believe you.

An angry creature rams the hull. It loses interest when you get far enough away, and an electrified hull sends it fleeing.]]))

page(creatures, _("creature", "Fish school"), "radar/creature_fish.png",
    {{DANGER, HARMLESS}, {SPEED, SLOWER}, {TORPEDOES, "1"}},
    _("guide", [[On sonar: a handful of bright sparks close together, without a shadow.

It drifts about and scatters when disturbed.]]))

page(creatures, _("creature", "Shark"), "radar/creature_shark.png",
    {{DANGER, RAMS}, {SPEED, FASTER}, {TORPEDOES, "1"}},
    _("guide", [[On sonar: a slim body with side fins and a tail. It bends as it swims, the faster the more.

You can't outrun an angry one. One torpedo is enough, or let it come close and electrify the hull.]]))

page(creatures, _("creature", "Kraken"), "radar/creature_kraken.png",
    {{DANGER, RAMS}, {SPEED, SLOWER}, {TORPEDOES, "3"}},
    _("guide", [[On sonar: a huge pointed body, with eight arms fanning out from the front of its head.

The arms throw themselves in front of torpedoes. They fan out ahead of it, so attack from behind. Losing arms doesn't hurt the body, but when the body dies, so do the arms.

It lies in wait. Passive sonar doesn't hear it until it moves.]]))

page(creatures, _("creature", "Leviathan"), "radar/creature_leviathan.png",
    {{DANGER, RAMS}, {SPEED, SLOWER}, {TORPEDOES, "6"}},
    _("guide", [[On sonar: a long smear without clear edges, several times the length of your sub.

Very large, very old and very hard to stop. It is slow, so leaving is the best plan.]]))

page(creatures, _("creature", "Jellyfish"), "radar/creature_jellyfish.png",
    {{DANGER, HARMLESS}, {SPEED, SLOWER}, {TORPEDOES, "1"}},
    _("guide", [[On sonar: a round bell with thin threads behind it.

It goes where the water takes it, and is pulled along in your wake. One that seems to follow you only does that.]]))

page(creatures, _("creature", "Manta ray"), "radar/creature_manta.png",
    {{DANGER, HARMLESS}, {SPEED, FASTER}, {TORPEDOES, "2"}},
    _("guide", [[On sonar: two wide wings and a thin tail.

Curious. It swims beside a passing sub for a while and then goes home.]]))

page(creatures, _("creature", "Whale"), "radar/creature_whale.png",
    {{DANGER, HARMLESS}, {SPEED, FASTER}, {TORPEDOES, "4"}},
    _("guide", [[On sonar: easily taken for a submarine. It has the same length and width, and doesn't bend as it swims. Look for the fluke at the tail and the flippers at its sides.

It comes to look at you and sings once it swims beside you. If it sings, hold your fire.]]))

local structures = ScienceDatabase():setName(_("guide", "Structures"))
structures:setLongDescription(_("guide", [[What people left on the sea floor. Structures never move, so passive sonar doesn't hear them.]]))

page(structures, _("structure", "Wreck"), "radar/structure_wreck.png", {{DANGER, HARMLESS}, {TORPEDOES, CANNOT_SINK}},
    _("guide", [[On sonar: a hull broken in two.

It lies on the floor. Subs and torpedoes pass over it.]]))

page(structures, _("structure", "Container"), "radar/structure_container.png", {{DANGER, HARMLESS}, {TORPEDOES, "1"}},
    _("guide", [[On sonar: a small block with sharp corners.]]))

page(structures, _("structure", "Base"), "radar/structure_base.png", {{DANGER, HARMLESS}, {TORPEDOES, CANNOT_SINK}},
    _("guide", [[On sonar: round domes joined by corridors, larger than any sub.

Bases of your own side are on the Navigation chart.]]))

page(structures, _("structure", "Base entrance"), "radar/structure_entrance.png",
    {{DANGER, HARMLESS}, {TORPEDOES, CANNOT_SINK}},
    _("guide", [[On sonar: a straight front against a rock wall.

The doors of a base that was built inside the rock.]]))

page(structures, _("structure", "Pipeline"), "radar/structure_pipeline.png",
    {{DANGER, HARMLESS}, {TORPEDOES, CANNOT_SINK}},
    _("guide", [[On sonar: a long straight line. Nothing in nature is this straight.

It lies on the floor. Subs and torpedoes pass over it. It always leads somewhere.]]))

local weapons = ScienceDatabase():setName(_("guide", "Weapons"))
weapons:setLongDescription(_("guide", [[What can sink you, and what keeps you afloat.]]))

page(weapons, _("guide", "Torpedo"), "gui/icons/weapon-homing.png", {{DANGER, _("guide", "3 hits sink you")}, {SPEED, FASTER}},
    _("guide", [[It runs straight until it is close to its target, and then steers at it. A wall stops it.

Incoming: the scope flashes TORPEDO at the bearing it comes from. Large torpedoes turn badly, so keep moving and turn your side to it. Or launch a decoy, or electrify the hull at the last moment.]]))

page(weapons, _("guide", "Decoy"), "gui/icons/weapon-decoy.png", {{DANGER, HARMLESS}, {SPEED, _("guide", "As fast as you")}},
    _("guide", [[A noisemaker, launched from a torpedo tube. A torpedo of the other side that comes near it goes for the decoy instead of you.

One decoy stops one torpedo. Launch it towards the torpedo and then turn away: a torpedo that loses its decoy runs straight on.

The enemy has them too. A small contact that sounds like a sub may be one.]]))

page(weapons, _("guide", "Mine"), "gui/icons/weapon-mine.png", {{DANGER, _("guide", "3 hits sink you")}, {TORPEDOES, "1"}},
    _("guide", [[On sonar: a small dot that never moves. Once Sonar has marked it as a mine, Helms sees a red ring: stay outside it.

Shoot it from a distance to clear it safely.]]))

page(weapons, _("guide", "Electrified hull"), "gui/icons/shields.png", {{_("guide", "Needs"), _("guide", "150% power")}},
    _("guide", [[Engineering gives the hull charger 150% power, and coolant so it doesn't overheat. Weapons charges the hull and fires it.

It destroys torpedoes close to the hull and sends creatures fleeing.]]))

local sonar = ScienceDatabase():setName(_("guide", "Reading the sonar"))
sonar:setLongDescription(_("guide", [[The scope shows what the last ping found. Nothing on it moves until you ping again.]]))

page(sonar, _("guide", "Echoes and shadows"), nil, {},
    _("guide", [[Bright means a strong echo: rock, steel, a large body. Dark behind something bright is its shadow, where the ping could not reach.

A long shadow belongs to something thick. No contact shows behind rock, so something may hide there.]]))

page(sonar, _("guide", "Short, Medium and Long"), nil, {},
    _("guide", [[Every ping has the same number of echoes. Short puts them close together and shows shapes. Long reaches far, but everything is a blur.

Find it on Long, then look at it on Short.]]))

page(sonar, _("guide", "Listening"), nil, {},
    _("guide", [[Arrows on the edge of the scope point at what passive sonar hears, with a rough distance. Only moving things make noise.

Slow down to hear more: your own engine drowns out the rest.]]))

page(sonar, _("guide", "Being heard"), nil, {},
    _("guide", [[Every ping tells others which way you are. The faster you go, the farther away they hear you.

Standing still behind rock without pinging, you are invisible.]]))
