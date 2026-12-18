-- Name: Seabed Test
-- Description: A flat seabed with a few known shapes, to check how sonar shows terrain.
-- Type: Development

--- Scenario
-- @script scenario_91_seabed_test
require("sonar_system.lua")
require("creatures.lua")
require("seabed_tools.lua")

function init()
    local playerSub = PlayerSpaceship():setTemplate("Test Sub"):setPosition(0, 0)
    enableSonarSystem(playerSub)
    onNewPlayerShip(function(ship)
        enableSonarSystem(ship)
    end)
    addSeabedGMFunctions()
    addCreatureGMFunctions()     -- no creatures on this map; the GM can create some to test their sonar looks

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
    -- North, behind the north wall: a sunken wreck, low enough (0.3) that sonar sees the floor behind it.
    -- About 2.5 km long so 125 m sonar samples can resolve it.
    seabedRidge({-1250, -11400}, {1000, -11400}, {1250, -11000}, {1000, -10600}, {-1250, -10600}, {-1250, -11400},
        250, 0.3)
    seabedRidge({-500, -11000}, {200, -11000}, 300, 0.45)

    -- One of every structure, and a mine, within 5 km of the sub
    SpaceStation():setTemplate("Base entrance"):setPosition(1500, -5050):setRotation(90)  -- in the north wall
    SpaceStation():setTemplate("Base"):setPosition(3500, -3000)
    SpaceStation():setTemplate("Container"):setPosition(1200, -1500):setRotation(30)
    SpaceStation():setTemplate("Wreck"):setPosition(-1500, 2200):setRotation(20)
    SpaceStation():setTemplate("Pipeline"):setPosition(600, 2800)
    SpaceStation():setTemplate("Pipeline"):setPosition(1400, 2800)
    Mine():setPosition(-1500, -2500)
end

function update(delta)
    updateSonar(delta)
    updateCreatures(delta)
end
