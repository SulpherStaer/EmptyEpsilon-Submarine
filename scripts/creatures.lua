-- Sea creatures: CpuShips of the "Creatures" faction, with templates in shiptemplates/customFrontier_Creatures.lua.
-- The sonar draws each creature in its own look, picked from the template's radar trace (creature_fish.png and so on).
-- This file gives scenarios and the GM three behaviours: fight (attack the nearest player sub), flight (swim away
-- from it) and freeze (stop dead, so passive sonar no longer hears it). A GM order from the right-click menu ends them.
--
-- The kraken is a fleet: a body (template "Kraken") and 8 arms (template "Kraken tentacle"), each its own CpuShip with
-- its own hull and bite. An arm never strays more than ARM_LENGTH from its body, wanders and now and then lashes at a
-- sub in reach, and throws itself in front of torpedoes heading for the body (see guardKraken). Its fourth mode, guard,
-- also keeps it between the body and the nearest sub. The arms die with the body. spawnKraken(x, y) makes one; a body
-- the GM creates grows its arms within a second.
--
-- Usage: require("creatures.lua") once, call addCreatureGMFunctions() from init() and updateCreatures(delta) from
-- update(delta). Spawn with CpuShip():setTemplate("Shark"):setPosition(x, y); within a second the update makes it
-- a creature (faction, no comms), also when the GM created it under another faction.
require("utils.lua")

local CREATURES_FACTION = "Creatures"
-- Templates that always become creatures. A new creature template works without this list if it is spawned with
-- setFaction("Creatures"); list it here so the GM can create it under any faction too.
local CREATURE_TEMPLATES = {
    ["Fish school"] = true, ["Shark"] = true, ["Kraken"] = true, ["Kraken tentacle"] = true, ["Leviathan"] = true
}
-- EE's default order, roaming, leaves a creature without weapons standing still; these wander about instead.
local WANDERING_TEMPLATES = {["Fish school"] = true}
local FLEE_DISTANCE = 6000      -- a fleeing creature swims on until the nearest player sub is this far away
local WANDER_DISTANCE = 1500    -- how far a wandering creature swims before it picks a new spot
local UPDATE_INTERVAL = 1       -- seconds between behaviour updates

-- The kraken (balance is a first guess; the arm's speed and bite are in customFrontier_Creatures.lua).
-- Homing torpedoes it takes to kill an arm. One medium homing torpedo does 35 damage
-- (src/spaceObjects/missiles/homingMissile.cpp:24, category_modifier * 35); large ones do 70, small 17.5.
local TENTACLE_TORPEDO_HITS = 1
local TENTACLE_HULL = TENTACLE_TORPEDO_HITS * 35    -- arms have no shields; hull 0 destroys them
local TENTACLE_FLIGHT_SPEED = 120   -- arms of a fleeing body speed up from the template's 60 to keep up
local KRAKEN_ARMS = 8
local ARM_LENGTH = 1500         -- an arm farther than this from its body is pulled back until it is half as far
local GUARD_INTERVAL = 0.25     -- seconds between guard updates: torpedoes are fast
local TORPEDO_WATCH = 4000      -- how far from the body the arms look out for torpedoes
local GUARD_DISTANCE = 450      -- guard point from the body's centre (its radius is 250, an arm's 80)
local GUARD_SPACING = 200       -- metres between arms standing guard side by side (an arm is 160 across)
local LASH_CHANCE = 0.03        -- chance per second that an idle arm lashes at a sub within reach
local LASH_TIME = 8             -- seconds a lash lasts
local TORPEDO_TYPES = {HomingMissile = true, Nuke = true, EMPMissile = true}
local FLY_BLIND = "Fly towards (ignore all)"    -- CpuShip:getOrder() strings
local IDLE = "Idle"

local updateTimer = 0
local guardTimer = 0
local krakens = {}  -- {body = CpuShip, tentacles = {CpuShip, ...}} per kraken

local function isCreature(object)
    return object.typeName == "CpuShip"
        and (object:getFaction() == CREATURES_FACTION or CREATURE_TEMPLATES[object:getTypeName()] ~= nil)
end

local function nearestPlayerSub(creature)
    local ships = getActivePlayerShips()
    local nearest = nil
    local nearestDistance = math.huge
    for index = 1, #ships do
        local ship = ships[index]
        local range = distance(creature, ship)
        if range < nearestDistance then
            nearest = ship
            nearestDistance = range
        end
    end
    return nearest, nearestDistance
end

-- The mode lasts while the creature keeps the order it gave; any other order (from the GM) ends it.
local function setMode(creature, mode)
    creature.creature_mode = mode
    creature.creature_order = creature:getOrder()
end

-- A kraken arm's blind flight (guard, leash) that arrived turns idle by itself (src/ai/ai.cpp); that is not the GM
-- taking over.
local function keepsOrder(creature, order)
    return order == creature.creature_order
        or (creature.kraken_body ~= nil and order == IDLE and creature.creature_order == FLY_BLIND)
end

-- Steer without ending the mode.
local function flyTo(creature, x, y)
    creature:orderFlyTowardsBlind(x, y)
    creature.creature_order = creature:getOrder()
end

local function swimAwayFrom(creature, threat)
    local x, y = creature:getPosition()
    local threatX, threatY = threat:getPosition()
    local dx = x - threatX
    local dy = y - threatY
    local length = math.max(1, math.sqrt(dx * dx + dy * dy))
    flyTo(creature, x + dx / length * FLEE_DISTANCE, y + dy / length * FLEE_DISTANCE)
end

--- Attack the nearest player sub. A creature without a bite (a fish school) swims at it instead.
function creatureFight(creature)
    local target = nearestPlayerSub(creature)
    if not target then
        return
    end
    if creature:getBeamWeaponRange(0) > 0 then
        creature:orderAttack(target)
    else
        creature:orderFlyTowardsBlind(target:getPosition())
    end
    setMode(creature, "fight")
end

--- Swim away from the nearest player sub until it is FLEE_DISTANCE away.
function creatureFlight(creature)
    local threat = nearestPlayerSub(creature)
    if not threat then
        return
    end
    swimAwayFrom(creature, threat)
    setMode(creature, "flight")
end

--- Stop dead: no orders, no target, so the creature slows to a halt and passive sonar stops hearing it.
function creatureFreeze(creature)
    creature:orderIdle()
    setMode(creature, "freeze")
end

--- Kraken arms only: keep between the body and the nearest sub, and block torpedoes (guardKraken).
function creatureGuard(creature)
    if creature.kraken_body then
        setMode(creature, "guard")
    end
end

local function wander(creature)
    local x, y = creature:getPosition()
    creature:orderFlyTowardsBlind(x + random(-WANDER_DISTANCE, WANDER_DISTANCE),
        y + random(-WANDER_DISTANCE, WANDER_DISTANCE))
end

-- Once per creature, also for ones the GM created from the template list.
local function setUpCreature(creature)
    creature.creature_ready = true
    creature:setFaction(CREATURES_FACTION)
    creature:setCommsScript("")     -- creatures do not answer hails
end

local function keepFleeing(creature)
    local threat, range = nearestPlayerSub(creature)
    if threat and range < FLEE_DISTANCE then
        swimAwayFrom(creature, threat)
    end
end

-- A fight outlives its first target: once that is gone, go for the nearest sub again.
-- A fish school has no target (it swims at the sub's last position), so this also keeps it chasing.
local function keepFighting(creature)
    if not creature:getOrderTarget() then
        creatureFight(creature)
    end
end

-- The kraken ------------------------------------------------------------------------------------------------------

local function unitVector(dx, dy)
    local length = math.max(1, math.sqrt(dx * dx + dy * dy))
    return dx / length, dy / length
end

local function growTentacles(body)
    body.kraken_grown = true    -- once only: a kraken whose arms were all cut off does not grow new ones
    local kraken = {body = body, tentacles = {}}
    local x, y = body:getPosition()
    for index = 1, KRAKEN_ARMS do
        local angle = index * 360 / KRAKEN_ARMS
        local tentacle = CpuShip():setTemplate("Kraken tentacle"):setRotation(angle)
        tentacle:setHullMax(TENTACLE_HULL):setHull(TENTACLE_HULL)
        local spread = ARM_LENGTH / 2
        tentacle:setPosition(x + math.cos(math.rad(angle)) * spread, y + math.sin(math.rad(angle)) * spread)
        setUpCreature(tentacle)
        tentacle.kraken_body = body
        kraken.tentacles[#kraken.tentacles + 1] = tentacle
    end
    krakens[#krakens + 1] = kraken
    body.kraken = kraken
end

--- A kraken at x, y: its body and 8 arms around it. Returns the body.
function spawnKraken(x, y)
    local body = CpuShip():setTemplate("Kraken"):setPosition(x, y)
    setUpCreature(body)
    growTentacles(body)
    return body
end

-- Drop dead arms from the list; when the body is gone, the arms die with it. Returns false for a dead kraken.
local function pruneKraken(kraken)
    local living = {}
    for index = 1, #kraken.tentacles do
        local tentacle = kraken.tentacles[index]
        if tentacle:isValid() then
            if kraken.body:isValid() then
                living[#living + 1] = tentacle
            else
                tentacle:destroy()
            end
        end
    end
    kraken.tentacles = living
    return kraken.body:isValid()
end

-- Homing torpedoes that will reach the body: aimed at it, or flying straight at it.
local function incomingTorpedoes(body)
    local x, y = body:getPosition()
    local nearby = getObjectsInRadius(x, y, TORPEDO_WATCH)
    local torpedoes = {}
    for index = 1, #nearby do
        local torpedo = nearby[index]
        if TORPEDO_TYPES[torpedo.typeName] then
            local torpedoX, torpedoY = torpedo:getPosition()
            local velocityX, velocityY = torpedo:getVelocity()
            local directionX, directionY = unitVector(velocityX, velocityY)
            local dx = x - torpedoX
            local dy = y - torpedoY
            local ahead = dx * directionX + dy * directionY
            local miss = math.abs(dx * directionY - dy * directionX)
            if torpedo:getTarget() == body or (ahead > 0 and miss < GUARD_DISTANCE) then
                torpedoes[#torpedoes + 1] = {torpedo = torpedo, distance = math.sqrt(dx * dx + dy * dy)}
            end
        end
    end
    table.sort(torpedoes, function(first, second) return first.distance < second.distance end)
    return torpedoes
end

local function nearestTentacle(tentacles, x, y)
    local nearest = nil
    local nearestDistance = math.huge
    for index = 1, #tentacles do
        local tentacle = tentacles[index]
        local range = distance(tentacle, x, y)
        if not tentacle.kraken_guarding and range < nearestDistance then
            nearest = tentacle
            nearestDistance = range
        end
    end
    return nearest
end

-- Arms block torpedoes: a torpedo hits the first enemy it touches (missileWeapon.cpp, collide), so an arm on the line
-- from the torpedo to the body takes the hit. One arm per torpedo, the nearest free one, which is any arm without a
-- fight, flight or freeze from the GM. Arms in guard mode that have no torpedo to block sit between the body and the
-- nearest sub. EE's orderDefendTarget would circle 2 km out (src/ai/ai.cpp), beyond the leash, so this steers by hand.
local function blockTorpedoes(body, free)
    local x, y = body:getPosition()
    local torpedoes = incomingTorpedoes(body)
    for index = 1, #torpedoes do
        local torpedoX, torpedoY = torpedoes[index].torpedo:getPosition()
        local directionX, directionY = unitVector(torpedoX - x, torpedoY - y)
        local guardX = x + directionX * GUARD_DISTANCE
        local guardY = y + directionY * GUARD_DISTANCE
        local tentacle = nearestTentacle(free, guardX, guardY)
        if tentacle then
            tentacle.kraken_guarding = true
            tentacle.kraken_lash_until = nil
            flyTo(tentacle, guardX, guardY)
        end
    end
end

-- Guards line up side by side across the line from the body to the sub, a wall the sub's torpedoes must pass.
local function holdGuard(body, free)
    local sub = nearestPlayerSub(body)
    if not sub then
        return
    end
    local x, y = body:getPosition()
    local subX, subY = sub:getPosition()
    local directionX, directionY = unitVector(subX - x, subY - y)
    local guards = 0
    for index = 1, #free do
        local tentacle = free[index]
        if tentacle.creature_mode == "guard" and not tentacle.kraken_guarding then
            -- Sideways from the line to the sub: 0, -1, +1, -2, +2 ... spacings.
            local side = math.ceil(guards / 2) * GUARD_SPACING * (guards % 2 == 0 and 1 or -1)
            guards = guards + 1
            flyTo(tentacle, x + directionX * GUARD_DISTANCE - directionY * side,
                y + directionY * GUARD_DISTANCE + directionX * side)
        end
    end
end

-- Arms are only fast while their body flees, so they keep up with it; otherwise they can't always beat a torpedo.
local function matchFlightSpeed(kraken)
    local fleeing = kraken.body.creature_mode == "flight"
    if fleeing == kraken.fleeing then
        return
    end
    kraken.fleeing = fleeing
    for index = 1, #kraken.tentacles do
        local tentacle = kraken.tentacles[index]
        if fleeing then
            tentacle.kraken_normal_speed = tentacle.kraken_normal_speed or tentacle:getImpulseMaxSpeed()
            tentacle:setImpulseMaxSpeed(TENTACLE_FLIGHT_SPEED)
        elseif tentacle.kraken_normal_speed then
            tentacle:setImpulseMaxSpeed(tentacle.kraken_normal_speed)
        end
    end
end

local function guardKraken(kraken)
    matchFlightSpeed(kraken)
    local free = {}
    for index = 1, #kraken.tentacles do
        local tentacle = kraken.tentacles[index]
        tentacle.kraken_guarding = nil
        if not tentacle.creature_mode or tentacle.creature_mode == "guard" then
            free[#free + 1] = tentacle
        end
    end
    blockTorpedoes(kraken.body, free)
    holdGuard(kraken.body, free)
end

-- An arm without orders drifts about near the body and now and then lashes at a sub within reach.
local function idleTentacle(tentacle, body)
    if tentacle.kraken_lash_until and getScenarioTime() < tentacle.kraken_lash_until then
        return
    end
    local sub, range = nearestPlayerSub(body)
    if sub and range < ARM_LENGTH and random(0, 1) < LASH_CHANCE then
        tentacle:orderAttack(sub)
        tentacle.kraken_lash_until = getScenarioTime() + LASH_TIME
        return
    end
    local order = tentacle:getOrder()
    if tentacle.kraken_lash_until or order == IDLE or order == "Roaming" then
        tentacle.kraken_lash_until = nil
        local x, y = body:getPosition()
        local angle = random(0, 2 * math.pi)
        local reach = random(GUARD_DISTANCE, ARM_LENGTH * 0.7)
        tentacle:orderFlyTowardsBlind(x + math.cos(angle) * reach, y + math.sin(angle) * reach)
    end
end

-- The leash: an arm that strayed past ARM_LENGTH swims back until it is half as far, keeping its mode.
local function pullBack(tentacle, body)
    local range = distance(tentacle, body)
    if range > ARM_LENGTH then
        tentacle.kraken_returning = true
    elseif range < ARM_LENGTH / 2 then
        tentacle.kraken_returning = nil
    end
    if not tentacle.kraken_returning then
        return false
    end
    local x, y = body:getPosition()
    local tentacleX, tentacleY = tentacle:getPosition()
    local directionX, directionY = unitVector(tentacleX - x, tentacleY - y)
    flyTo(tentacle, x + directionX * ARM_LENGTH / 3, y + directionY * ARM_LENGTH / 3)
    return true
end

local function updateTentacle(tentacle, body)
    local mode = tentacle.creature_mode
    if mode == "freeze" or tentacle.kraken_guarding or pullBack(tentacle, body) then
        return
    end
    if mode == "flight" then
        keepFleeing(tentacle)
    elseif mode == "fight" then
        keepFighting(tentacle)
    elseif not mode then
        idleTentacle(tentacle, body)
    end
end

-- Creatures ----------------------------------------------------------------------------------------------------

-- Fish wander, and a mode carries on (flight, fight) until it is done or the GM gives another order.
local function keepBehaviour(creature, order)
    if creature.creature_mode == "flight" then
        keepFleeing(creature)
    elseif creature.creature_mode == "fight" then
        keepFighting(creature)
    elseif not creature.creature_mode and WANDERING_TEMPLATES[creature:getTypeName()]
        and (order == IDLE or order == "Roaming") then
        wander(creature)
    end
end

local function updateCreature(creature)
    if not creature.creature_ready then
        setUpCreature(creature)
    end
    local order = creature:getOrder()
    if creature.creature_mode and not keepsOrder(creature, order) then
        creature.creature_mode = nil
    end
    if creature.kraken_body then
        if creature.kraken_body:isValid() then    -- a dead body's arms are destroyed on the guard tick
            updateTentacle(creature, creature.kraken_body)
        end
        return
    end
    if creature:getTypeName() == "Kraken" and not creature.kraken_grown then
        growTentacles(creature)
    end
    keepBehaviour(creature, order)
end

function updateCreatures(delta)
    guardTimer = guardTimer - delta
    if guardTimer <= 0 then
        guardTimer = GUARD_INTERVAL
        local living = {}
        for index = 1, #krakens do
            if pruneKraken(krakens[index]) then
                living[#living + 1] = krakens[index]
                guardKraken(krakens[index])
            end
        end
        krakens = living
    end
    updateTimer = updateTimer - delta
    if updateTimer > 0 then
        return
    end
    updateTimer = UPDATE_INTERVAL
    local objects = getAllObjects()
    for index = 1, #objects do
        local object = objects[index]
        if object:isValid() and isCreature(object) then
            updateCreature(object)
        end
    end
end

-- A behaviour given to a kraken's body goes to its arms too.
local function applyToSelection(selection, behaviour)
    for index = 1, #selection do
        local object = selection[index]
        if isCreature(object) then
            behaviour(object)
            local tentacles = object.kraken and object.kraken.tentacles or {}
            for tentacleIndex = 1, #tentacles do
                if tentacles[tentacleIndex]:isValid() then
                    behaviour(tentacles[tentacleIndex])
                end
            end
        end
    end
end

--- GM buttons that act on the creatures among the selected objects.
-- Each callback reads a global first: EE needs a callback's first upvalue to be its environment (_ENV).
function addCreatureGMFunctions()
    addGMFunction(_("buttonGM", "Creatures: fight"), function()
        local selection = getGMSelection()
        applyToSelection(selection, creatureFight)
    end)
    addGMFunction(_("buttonGM", "Creatures: flight"), function()
        local selection = getGMSelection()
        applyToSelection(selection, creatureFlight)
    end)
    addGMFunction(_("buttonGM", "Creatures: freeze"), function()
        local selection = getGMSelection()
        applyToSelection(selection, creatureFreeze)
    end)
    addGMFunction(_("buttonGM", "Kraken: guard"), function()
        local selection = getGMSelection()
        applyToSelection(selection, creatureGuard)
    end)
end
