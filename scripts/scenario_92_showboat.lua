-- Name: Showboat
-- Description: Sonar tour up a canyon: skittish fish, a silent sub in a side cave, a guarding shark, a sleeping kraken.
-- Type: Development

--- Scenario
-- @script scenario_92_showboat
-- Map (negative y is north): the player starts at the canyon mouth (0, 2000) and the canyon runs north for 16 km.
-- Everything here is plain Lua on top of creatures.lua and sonar_system.lua; the GM can take over any contact
-- with a right-click order or the Creatures buttons, and the scripted behaviour then lets go of it.
require("sonar_system.lua")
require("creatures.lua")
require("utils.lua")

local CANYON = {{0, 0}, {800, -4000}, {-600, -8000}, {0, -12000}, {1500, -16000}}
local CAVE_MOUTH = {-600, -8000}
local CAVE_END = {-4200, -8600}
local FISH_HOME = {600, -3800}
local SHARK_POST = {0, -12000}
local BASIN = {1500, -20000}

local FISH_SCARE_DISTANCE = 1500    -- a sub closer than this scatters the fish
local FISH_HOME_DISTANCE = 300      -- the school drifts back until it is this close to home
local SUB_SPOTTED_DISTANCE = 1000   -- the hiding sub fights when a player sub comes this close or hits it
local SUB_GIVE_UP_DISTANCE = 6000   -- and goes back to hiding once every player sub is this far away
local UPDATE_INTERVAL = 1

local fish = nil
local hidingSub = nil
local hidingSubHull = 0
local updateTimer = 0

local function nearestPlayer(object)
    local ships = getActivePlayerShips()
    local nearest = nil
    local nearestDistance = math.huge
    for index = 1, #ships do
        local range = distance(object, ships[index])
        if range < nearestDistance then
            nearest = ships[index]
            nearestDistance = range
        end
    end
    return nearest, nearestDistance
end

-- Scripted behaviour stops as soon as someone else (the GM) gives the object a different order.
local function scriptedOrder(object, order)
    object.showboat_order = order
end

local function stillScripted(object)
    return object ~= nil and object:isValid() and object.showboat_order ~= nil
        and object:getOrder() == object.showboat_order
end

local function swimHome(school)
    school:orderFlyTowardsBlind(FISH_HOME[1], FISH_HOME[2])
    scriptedOrder(school, "Fly towards (ignore all)")
end

-- The fish keep to their spot and dart away from a sub that comes too close, then drift back.
local function updateFish()
    if not stillScripted(fish) then
        return
    end
    local threat, range = nearestPlayer(fish)
    if threat and range < FISH_SCARE_DISTANCE then
        local x, y = fish:getPosition()
        local threatX, threatY = threat:getPosition()
        local dx = x - threatX
        local dy = y - threatY
        local length = math.max(1, math.sqrt(dx * dx + dy * dy))
        fish:orderFlyTowardsBlind(x + dx / length * FISH_SCARE_DISTANCE, y + dy / length * FISH_SCARE_DISTANCE)
    elseif distance(fish, FISH_HOME[1], FISH_HOME[2]) > FISH_HOME_DISTANCE then
        swimHome(fish)
    end
end

local function hide(sub)
    sub:orderIdle()     -- a stopped sub makes no noise, so only an active ping finds it
    sub.showboat_hiding = true
    scriptedOrder(sub, "Idle")
end

-- The enemy sub lies still at the end of the cave. It breaks cover when found up close or shot at.
local function updateHidingSub()
    if not stillScripted(hidingSub) then
        return
    end
    local threat, range = nearestPlayer(hidingSub)
    local hull = hidingSub:getHull()
    local hit = hull < hidingSubHull
    hidingSubHull = hull
    if hidingSub.showboat_hiding then
        if threat and (range < SUB_SPOTTED_DISTANCE or hit) then
            hidingSub.showboat_hiding = false
            hidingSub:orderAttack(threat)
            scriptedOrder(hidingSub, "Attack")
        end
    elseif not threat or range > SUB_GIVE_UP_DISTANCE then
        hidingSub:orderFlyTowardsBlind(CAVE_END[1], CAVE_END[2])
        scriptedOrder(hidingSub, "Fly towards (ignore all)")
    elseif hidingSub:getOrder() == "Fly towards (ignore all)"
        and distance(hidingSub, CAVE_END[1], CAVE_END[2]) < 300 then
        hide(hidingSub)
    end
end

local function buildSeabed()
    seabedSeed(42)
    -- Canyon walls first, then the channels: a later channel cuts through an earlier ridge.
    seabedRidge({-1700, 0}, {-900, -4000}, {-2300, -8000}, {-1700, -12000}, {-200, -16000}, 900)
    seabedRidge({1700, 0}, {2500, -4000}, {1100, -8000}, {1700, -12000}, {3200, -16000}, 900)
    seabedChannel(CANYON[1], CANYON[2], CANYON[3], CANYON[4], CANYON[5], 1600)
    -- The narrows the shark guards
    seabedRidge({-1000, -12000}, 500, 0.5)
    -- Side cave off the west wall: a dead-end tunnel
    seabedChannel(CAVE_MOUTH, {-2600, -8300}, CAVE_END, 900)
    -- Open basin north of the canyon, clear of rock: room for the kraken
    seabedChannel({1500, -16000}, BASIN, 1600)
    seabedChannel(BASIN, 7000)
end

function init()
    buildSeabed()
    local playerSub = PlayerSpaceship():setTemplate("Test Sub"):setPosition(0, 2000):setHeading(0)
    enableSonarSystem(playerSub, {playSound = true})
    onNewPlayerShip(function(ship)
        enableSonarSystem(ship)
    end)
    addCreatureGMFunctions()

    fish = CpuShip():setTemplate("Fish school"):setFaction("Creatures"):setPosition(FISH_HOME[1], FISH_HOME[2])
    swimHome(fish)

    local shark = CpuShip():setTemplate("Shark"):setFaction("Creatures"):setPosition(SHARK_POST[1], SHARK_POST[2])
    shark:orderDefendLocation(SHARK_POST[1], SHARK_POST[2])

    hidingSub = CpuShip():setTemplate("Test Sub"):setFaction("Kraylor"):setCallSign(_("callsign", "Silent Running"))
    hidingSub:setPosition(CAVE_END[1], CAVE_END[2]):setHeading(90)
    hidingSubHull = hidingSub:getHull()
    hide(hidingSub)

    -- Sleeping in the basin: Idle, so it is silent on passive. Wake it with the GM Creatures buttons.
    CpuShip():setTemplate("Kraken"):setFaction("Creatures"):setPosition(BASIN[1], BASIN[2]):orderIdle()
end

function update(delta)
    updateSonar(delta)
    updateCreatures(delta)
    updateTimer = updateTimer - delta
    if updateTimer > 0 then
        return
    end
    updateTimer = UPDATE_INTERVAL
    updateFish()
    updateHidingSub()
end
