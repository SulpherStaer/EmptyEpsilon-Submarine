-- Sea creatures: CpuShips of the "Creatures" faction (factionInfo_customFrontier.lua), behaviours in creatures.lua.
-- The radar trace image is the creature's shape and shadow on the sonar, and its name picks the look: creature_fish
-- (sparks), creature_leviathan (soft, with ghosts) or any other creature_ name (the plain shape). How to draw one and
-- add a template: submarine/guides/creature-shapes.md.
-- Hulls count in large torpedoes of 35 damage (homingMissile.cpp): a shark takes 1, a kraken 3, a leviathan 6.
-- The bite is a short beam; its range must reach past the creature's own radius (model_data_customFrontier.lua).

local function creatureTemplate(name, localeName, subclass, model)
    local template = ShipTemplate():setName(name):setLocaleName(localeName)
    template:setClass(_("class", "Creature"), subclass)
    template:setModel(model):setRadarTrace(model .. ".png")
    template:setJumpDrive(false)
    template:setLongRangeRadarRange(5000)   -- how far a roaming creature notices prey
    template:setShortRangeRadarRange(2500)
    return template
end

local fish = creatureTemplate("Fish school", _("creature", "Fish school"), _("subclass", "Fish"), "creature_fish")
fish:setDescription(_("creature", "A school of small fish. Harmless; it drifts about and scatters when disturbed."))
fish:setHull(10)
fish:setSpeed(50, 15, 30)

local shark = creatureTemplate("Shark", _("creature", "Shark"), _("subclass", "Predator"), "creature_shark")
shark:setDescription(_("creature", "A large shark. Fast, and it bites."))
shark:setHull(30)
shark:setSpeed(80, 12, 40)
shark:setBeamWeapon(0, 60, 0, 300, 3, 3)

local kraken = creatureTemplate("Kraken", _("creature", "Kraken"), _("subclass", "Monster"), "creature_kraken")
kraken:setDescription(_("creature", "A giant squid. Its arms reach far."))
kraken:setHull(75)
kraken:setSpeed(40, 8, 20)
kraken:setBeamWeapon(0, 120, 0, 650, 4, 5)

-- The kraken's arms, spawned with the body by creatures.lua (spawnKraken), so hidden from the GM's Create list.
-- Deliberately imperfect (Sil): a little faster than the body (40) but much slower than a homing torpedo (100, 200 or
-- 400 a second from large, medium or small tubes), so they don't always get in front of one. Only while the body
-- flees do they speed up (creatures.lua, TENTACLE_FLIGHT_SPEED). Their hull is set from TENTACLE_TORPEDO_HITS there.
local tentacle = creatureTemplate("Kraken tentacle", _("creature", "Kraken tentacle"), _("subclass", "Monster"),
    "creature_tentacle")
tentacle:setDescription(_("creature", "One of a kraken's arms. It grabs at anything near its body."))
tentacle:hidden()
tentacle:setHull(35)   -- overridden by creatures.lua from TENTACLE_TORPEDO_HITS
tentacle:setSpeed(60, 30, 40)
tentacle:setBeamWeapon(0, 90, 0, 250, 3, 1)

local leviathan = creatureTemplate("Leviathan", _("creature", "Leviathan"), _("subclass", "Monster"),
    "creature_leviathan")
leviathan:setDescription(_("creature", "Something very large and very old. Slow, but its bite can crack a hull."))
leviathan:setHull(200)
leviathan:setSpeed(30, 4, 10)
leviathan:setBeamWeapon(0, 90, 0, 750, 6, 12)
