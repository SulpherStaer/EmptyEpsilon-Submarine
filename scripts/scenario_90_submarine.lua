-- Name: Submarine
-- Description: A random ocean with every sea creature within Long sonar range, and an enemy sub just outside it.
-- The enemy sub is a second player ship, for the Single Pilot station. The GM can add more and make creatures fight.
-- Type: Development

--- Scenario
-- @script scenario_90_submarine
require("sonar_system.lua")
require("creatures.lua")

-- TODO: the "Random asteroid field" and "Random nebula field" GM buttons were disabled because their
-- placement loops repeated N times without using the counter. Rebuild them as an underwater
-- terrain generator (rock fields, kelp) when we design the map.
--[[
local function cleanup()
    local objects = getAllObjects()
    for index = 1, #objects do
        local obj = objects[index]
        if obj.typeName == "PlayerSpaceship" then
            obj:setPosition(random(-100, 100), random(-100, 100))
        else
            obj:destroy()
        end
    end
end

    addGMFunction(_("buttonGM", "Random asteroid field"), function()
        cleanup()
        for n = 1, 1000 do
            Asteroid():setPosition(random(-50000, 50000), random(-50000, 50000)):setSize(random(100, 500))
            VisualAsteroid():setPosition(random(-50000, 50000), random(-50000, 50000)):setSize(random(100, 500))
        end
    end)
    addGMFunction(_("buttonGM", "Random nebula field"), function()
        cleanup()
        for n = 1, 50 do
            Nebula():setPosition(random(-50000, 50000), random(-50000, 50000))
        end
    end)
]]

local LONG_RANGE = 18000        -- the Long setting in src/screens/crew6/sonarScreen.cpp
local WANDER_ROOM = 2000        -- creatures wander about 1500 from where they start (WANDER_DISTANCE in creatures.lua)
local CREATURES = {
    {name = "Fish school", nearest = 2500},
    {name = "Jellyfish", nearest = 2500},
    {name = "Whale", nearest = 4000},
    {name = "Fish school", nearest = 2500},
    {name = "Shark", nearest = 4000},
    {name = "Manta ray", nearest = 4000},
    {name = "Leviathan", nearest = 7000},
    {name = "Jellyfish", nearest = 2500},
    {name = "Kraken", nearest = 9000}
}

-- Each creature gets its own slice of the circle around the player, so none starts on top of another.
local function placeCreatures()
    local slice = 2 * math.pi / #CREATURES
    local turn = random(0, 2 * math.pi)
    for index = 1, #CREATURES do
        local creature = CREATURES[index]
        local angle = turn + slice * (index + random(-0.2, 0.2))
        local range = random(creature.nearest, LONG_RANGE - WANDER_ROOM)
        local x = math.cos(angle) * range
        local y = math.sin(angle) * range
        if creature.name == "Kraken" then
            spawnKraken(x, y)
        else
            CpuShip():setTemplate(creature.name):setPosition(x, y)
        end
    end
end

local function isSelected(obj, selection)
    for index = 1, #selection do
        if obj == selection[index] then
            return true
        end
    end
    return false
end

function init()
    local playerSub = PlayerSpaceship():setTemplate("Test Sub"):setPosition(0, 0)
    local angle = random(0, 2 * math.pi)
    local range = LONG_RANGE + 1000
    local enemySub = PlayerSpaceship():setTemplate("Test Sub"):setFaction("Kraylor")
    enemySub:setPosition(math.cos(angle) * range, math.sin(angle) * range)
    enableSonarSystem(playerSub)
    enableSonarSystem(enemySub)
    placeCreatures()
    addCreatureGMFunctions()

    addGMFunction(_("buttonGM", "Delete unselected"), function()
        local selection = getGMSelection()
        local objects = getAllObjects()
        for index = 1, #objects do
            if not isSelected(objects[index], selection) then
                objects[index]:destroy()
            end
        end
    end)

    -- Registered after the scenario's own subs exist, so they keep the options above. Ships the
    -- crew creates later from the ship selection screen get sonar with the defaults.
    onNewPlayerShip(function(ship)
        enableSonarSystem(ship)
    end)
end

function update(delta)
    updateSonar(delta)
    updateCreatures(delta)
end
