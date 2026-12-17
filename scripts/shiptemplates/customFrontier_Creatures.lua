-- Sea creatures: CpuShips of the "Creatures" faction (factionInfo_customFrontier.lua), behaviours in creatures.lua.
-- The radar trace image is the creature's shape and shadow on the sonar, and its name picks the look: creature_fish,
-- creature_shark, creature_kraken or creature_leviathan (any name starting with one of those). How to draw one and add
-- a template: submarine/guides/creature-shapes.md.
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
shark:setHull(60)
shark:setSpeed(80, 12, 40)
shark:setBeamWeapon(0, 60, 0, 300, 3, 6)

local kraken = creatureTemplate("Kraken", _("creature", "Kraken"), _("subclass", "Monster"), "creature_kraken")
kraken:setDescription(_("creature", "A giant octopus. Its arms reach far, and it never looks the same twice."))
kraken:setHull(150)
kraken:setSpeed(40, 8, 20)
kraken:setBeamWeapon(0, 120, 0, 450, 4, 10)

local leviathan = creatureTemplate("Leviathan", _("creature", "Leviathan"), _("subclass", "Monster"),
    "creature_leviathan")
leviathan:setDescription(_("creature", "Something very large and very old. Slow, but one bite can crack a hull."))
leviathan:setHull(400)
leviathan:setSpeed(30, 4, 10)
leviathan:setBeamWeapon(0, 90, 0, 750, 6, 25)
