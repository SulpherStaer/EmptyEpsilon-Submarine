-- Name: Showboat
-- Description: Sonar tour up a canyon: skittish fish, a silent sub in a side cave, a shark, a sleeping kraken.
-- Sea creatures are neutral until the GM turns them to the Hostile faction.
-- Type: Development

--- Scenario
-- @script scenario_92_showboat
-- Map (negative y is north): the player starts at the canyon mouth (0, 2000) and the canyon runs north for 16 km.
-- Everything here is plain Lua on top of creatures.lua and sonar_system.lua; the GM can take over any contact
-- with a right-click order or the Creatures buttons, and the scripted behaviour then lets go of it.
require("sonar_system.lua")
require("creatures.lua")
require("seabed_tools.lua")
require("utils.lua")

local CANYON = {{0, 0}, {800, -4000}, {-600, -8000}, {0, -12000}, {1500, -16000}}
local CAVE_MOUTH = {-600, -8000}
local CAVE_END = {-4200, -8600}
local FISH_HOME = {600, -3800}
local SHARK_POST = {0, -12000}
local BASIN = {1500, -22500}   -- its ring of cliffs starts where the canyon ends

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
    if object == nil or not object:isValid() or object.showboat_order == nil then
        return false
    end
    local order = object:getOrder()
    -- EE turns a blind flight into Idle when it arrives; that is still our order, not the GM's.
    if order == "Idle" and object.showboat_order == "Fly towards (ignore all)" then
        object.showboat_order = order
    end
    return order == object.showboat_order
end

local function swimHome(school)
    school:orderFlyTowardsBlind(FISH_HOME[1], FISH_HOME[2])
    scriptedOrder(school, "Fly towards (ignore all)")
end

-- The fish keep to their spot and dart away from a sub that comes too close, then drift back.
local function updateFish()
    if not stillScripted(fish) or fish.creature_mode == "flight" then    -- shot at: creatures.lua makes it flee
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

-- Found up close or shot at: the hiding sub breaks cover and fights.
local function hidingSubFound(threat, range)
    local hull = hidingSub:getHull()
    local hit = hull < hidingSubHull
    hidingSubHull = hull
    return threat ~= nil and (range < SUB_SPOTTED_DISTANCE or hit)
end

-- The enemy sub lies still at the end of the cave. It breaks cover when found, and slinks back once the coast is clear.
local function updateHidingSub()
    if not stillScripted(hidingSub) then
        return
    end
    local threat, range = nearestPlayer(hidingSub)
    local found = hidingSubFound(threat, range)
    local attacking = hidingSub:getOrder() == "Attack"
    if hidingSub.showboat_hiding then
        if found then
            hidingSub.showboat_hiding = false
            hidingSub:orderAttack(threat)
            scriptedOrder(hidingSub, "Attack")
        end
    elseif not attacking and distance(hidingSub, CAVE_END[1], CAVE_END[2]) < 300 then
        hide(hidingSub)     -- back in the cave
    elseif attacking and (not threat or range > SUB_GIVE_UP_DISTANCE) then
        hidingSub:orderFlyTowardsBlind(CAVE_END[1], CAVE_END[2])
        scriptedOrder(hidingSub, "Fly towards (ignore all)")
    end
end

-- A ring of waypoints around center, leaving out the arc between gapFrom and gapTo degrees (0 = east, 90 = south).
local function ringPoints(center, radius, gapFrom, gapTo)
    local points = {}
    for degrees = gapTo, gapFrom + 360, 15 do
        local angle = math.rad(degrees)
        points[#points + 1] = {center[1] + math.cos(angle) * radius, center[2] + math.sin(angle) * radius}
    end
    return points
end

-- Seed 0: a flat, open floor with nothing on it but the shapes below, so every bright return is a wall.
local function buildSeabed()
    seabedSeed(0)
    local westWall = {}
    local eastWall = {}
    for index = 1, #CANYON do
        westWall[index] = {CANYON[index][1] - 2400, CANYON[index][2]}
        eastWall[index] = {CANYON[index][1] + 2400, CANYON[index][2]}
    end
    westWall[#westWall + 1] = 2400
    eastWall[#eastWall + 1] = 2400
    seabedRidge(table.unpack(westWall))
    seabedRidge(table.unpack(eastWall))
    -- A rock massif against the west wall, with the cave tunnelled into it
    seabedRidge({-4300, -8500}, 3200)
    seabedChannel(CAVE_MOUTH, {-2600, -8300}, CAVE_END, 900)
    -- The narrows the shark patrols: two boulders pinch the canyon
    seabedRidge({-1000, -12000}, 700)
    seabedRidge({1000, -12000}, 700)
    -- The basin: a ring of cliffs, open towards the canyon in the south
    local ring = ringPoints(BASIN, 6000, 70, 110)
    ring[#ring + 1] = 2000
    seabedRidge(table.unpack(ring))
end

function init()
    buildSeabed()
    local playerSub = PlayerSpaceship():setTemplate("Test Sub"):setPosition(0, 2000):setHeading(0)
    playerSub:commandTargetRotation(-90)  -- keep pointing north
    enableSonarSystem(playerSub)
    onNewPlayerShip(function(ship)
        enableSonarSystem(ship)
    end)
    addCreatureGMFunctions()
    addSeabedGMFunctions()

    fish = CpuShip():setTemplate("Fish school"):setFaction("Creatures"):setPosition(FISH_HOME[1], FISH_HOME[2])
    swimHome(fish)

    local shark = CpuShip():setTemplate("Shark"):setFaction("Creatures"):setPosition(SHARK_POST[1], SHARK_POST[2])
    shark:orderDefendLocation(SHARK_POST[1], SHARK_POST[2])

    hidingSub = CpuShip():setTemplate("Test Sub"):setFaction("Kraylor"):setCallSign(_("callsign", "Silent Running"))
    hidingSub:setPosition(CAVE_END[1], CAVE_END[2]):setHeading(90)
    hidingSubHull = hidingSub:getHull()
    hide(hidingSub)

    -- Asleep in the basin: body and arms frozen, so it is silent on passive and its arms don't guard yet.
    -- Wake it from the GM screen: select the body and pick the Hostile faction, or press "Creatures: fight".
    local kraken = spawnKraken(BASIN[1], BASIN[2])
    creatureFreeze(kraken)
    for index = 1, #kraken.kraken.tentacles do
        creatureFreeze(kraken.kraken.tentacles[index])
    end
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
