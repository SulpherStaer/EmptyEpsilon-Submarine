-- Name: Seabed Test
-- Description: A flat seabed with a few known shapes, to check how sonar shows terrain.
-- Type: Development

--- Scenario
-- @script scenario_91_seabed_test
require("sonar_system.lua")

function init()
    local playerSub = PlayerSpaceship():setTemplate("Test Sub"):setPosition(0, 0)
    enableSonarSystem(playerSub, {playSound = true})
    onNewPlayerShip(function(ship)
        enableSonarSystem(ship)
    end)

    -- Flat floor: only the shapes below exist; submarine/seabed-test-map.png draws them.
    -- The sub starts at 0, 0; negative y is north.
    seabedSeed(0)
    -- North: a straight wall 6 km away
    seabedRidge({-8000, -6000}, {8000, -6000}, 1500)
    -- East: a round hill (seamount) 9 km away
    seabedRidge({9000, 0}, 4000)
    -- South: canyon, near wall at 5 km
    seabedRidge({-8000, 5000}, {8000, 5000}, 1500)
    -- South: canyon, far wall at 10 km
    seabedRidge({-8000, 10000}, {8000, 10000}, 1500)
    -- West: a small peak 4 km away
    seabedRidge({-4000, 0}, 1200)
    -- West: a wall 12 km away, behind the small peak
    seabedRidge({-12000, -4000}, {-12000, 4000}, 1500)
end

function update(delta)
    updateSonar(delta)
end
