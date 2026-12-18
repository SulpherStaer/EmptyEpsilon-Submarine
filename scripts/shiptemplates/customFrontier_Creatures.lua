-- Sea creatures: CpuShips of the "Creatures" faction (factionInfo_customFrontier.lua), behaviours in creatures.lua.
-- The radar trace image is the creature's shape and shadow on the sonar, and its name picks the look: creature_fish
-- (sparks), creature_leviathan (soft, with ghosts) or any other creature_ name (the plain shape). How to draw one and
-- add a template: submarine/guides/creature-shapes.md.
-- Hulls count in large torpedoes of 35 damage (homingMissile.cpp): a shark takes 1, a manta 2, a kraken 3, a whale 4,
-- a leviathan 6. No creature has a weapon: hostile ones ram, steered by creatures.lua. The last number of setSpeed is
-- the reverse speed: 0, so that none of them ever swims backwards.

local function creatureTemplate(name, localeName, subclass, model)
    local template = ShipTemplate():setName(name):setLocaleName(localeName)
    template:setClass(_("class", "Creature"), subclass)
    template:setModel(model):setRadarTrace(model .. ".png")
    template:setJumpDrive(false)
    template:setLongRangeRadarRange(5000)
    template:setShortRangeRadarRange(2500)
    return template
end

local fish = creatureTemplate("Fish school", _("creature", "Fish school"), _("subclass", "Fish"), "creature_fish")
fish:setDescription(_("creature", "A school of small fish. Harmless; it drifts about and scatters when disturbed."))
fish:setHull(10)
fish:setSpeed(50, 15, 30, 0)

local shark = creatureTemplate("Shark", _("creature", "Shark"), _("subclass", "Predator"), "creature_shark")
shark:setDescription(_("creature", "A large shark. Fast, and it rams when it is angry."))
shark:setHull(30)
shark:setSpeed(80, 12, 40, 0)

local kraken = creatureTemplate("Kraken", _("creature", "Kraken"), _("subclass", "Monster"), "creature_kraken")
kraken:setDescription(_("creature", "A giant squid. Its arms reach far."))
kraken:setHull(75)
kraken:setSpeed(40, 8, 20, 0)     -- creatures.lua lets the body, and only the body, jet away backwards when it flees

-- The kraken's arms, spawned with the body by creatures.lua (spawnKraken), so hidden from the GM's Create list.
-- Deliberately imperfect: a little faster than the body (40) but much slower than a homing torpedo (100, 200 or
-- 400 a second from large, medium or small tubes), so they don't always get in front of one. Only while the body
-- flees do they speed up (creatures.lua, TENTACLE_FLIGHT_SPEED). Their hull is set from TENTACLE_TORPEDO_HITS there.
local tentacle = creatureTemplate("Kraken tentacle", _("creature", "Kraken tentacle"), _("subclass", "Monster"),
    "creature_tentacle")
tentacle:setDescription(_("creature", "One of a kraken's arms. It grabs at anything near its body."))
tentacle:hidden()
tentacle:setHull(35)   -- overridden by creatures.lua from TENTACLE_TORPEDO_HITS
tentacle:setSpeed(60, 30, 40, 0)

local leviathan = creatureTemplate("Leviathan", _("creature", "Leviathan"), _("subclass", "Monster"),
    "creature_leviathan")
leviathan:setDescription(_("creature", "Something very large and very old. Slow, but hard to stop."))
leviathan:setHull(200)
leviathan:setSpeed(30, 4, 10, 0)

-- The peaceful ones: creatures.lua never lets them attack.
local jellyfish = creatureTemplate("Jellyfish", _("creature", "Jellyfish"), _("subclass", "Jelly"),
    "creature_jellyfish")
jellyfish:setDescription(_("creature", "A large jellyfish. It drifts wherever the water takes it, also in your wake."))
jellyfish:setHull(10)
jellyfish:setSpeed(15, 10, 5, 0)

local manta = creatureTemplate("Manta ray", _("creature", "Manta ray"), _("subclass", "Ray"), "creature_manta")
manta:setDescription(_("creature", "A huge, curious ray. It likes to swim along with a sub for a while."))
manta:setHull(40)
manta:setSpeed(75, 20, 30, 0)

local whale = creatureTemplate("Whale", _("creature", "Whale"), _("subclass", "Whale"), "creature_whale")
whale:setDescription(_("creature", "A gentle giant. It comes to look at a sub that passes by, singing."))
whale:setHull(120)
whale:setSpeed(80, 15, 20, 0)
