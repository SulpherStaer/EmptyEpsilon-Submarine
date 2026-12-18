-- Name: Submarine Test
-- Description: Two test subs and a few sea creatures. Use the GM screen to add contacts and to make creatures fight,
-- flee or freeze.
-- Type: Development

--- Scenario
-- @script scenario_90_submarine
require("sonar_system.lua")
require("creatures.lua")
require("seabed_tools.lua")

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

local function isSelected(obj, selection)
    for index = 1, #selection do
        if obj == selection[index] then
            return true
        end
    end
    return false
end

function init()
    local playerSub = PlayerSpaceship():setTemplate("Test Sub"):setPosition(33176, 18624)
    local enemySub = PlayerSpaceship():setTemplate("Test Sub"):setPosition(-17372, -10302):setFaction("Kraylor")
    enableSonarSystem(playerSub)
    enableSonarSystem(enemySub)

    -- The rest of the seabed is generated from a random seed; these shape it near the player.
    seabedChannel({30000, 14000}, {33000, 18600}, {38000, 20000}, {44000, 26000}, 1500)
    seabedRidge({29000, 21500}, {34000, 22500}, {39000, 24000}, 1200)

    -- Sea life around the player: a fish school close by, the predators further out. Scripted CpuShips start idle,
    -- so the predators lurk silently until the GM turns them to the Hostile faction or uses the creature buttons.
    CpuShip():setTemplate("Fish school"):setPosition(34500, 17600)
    CpuShip():setTemplate("Shark"):setPosition(36000, 15500)
    spawnKraken(29000, 15000)
    CpuShip():setTemplate("Leviathan"):setPosition(38000, 26000)
    addCreatureGMFunctions()
    addSeabedGMFunctions()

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
