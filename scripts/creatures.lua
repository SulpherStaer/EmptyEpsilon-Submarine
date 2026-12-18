-- Sea creatures: CpuShips of the "Creatures" faction, with templates in shiptemplates/customFrontier_Creatures.lua.
-- The sonar draws each creature in its own look, picked from the template's radar trace (creature_fish.png and so on).
-- This file gives scenarios and the GM three behaviours: fight (attack the nearest player sub), flight (swim away
-- from it) and freeze (stop dead, so passive sonar no longer hears it). A GM right-click order ends them.
--
-- Creatures are neutral and never attack by themselves. Turning one to the "Hostile" faction (the faction selector,
-- setFaction or the fight button) makes it attack; back to "Creatures" makes it stop. A sub that electrifies
-- its hull turns every creature in reach back to neutral and makes it swim away (shockCreatures).
-- The GM switches per sub whether hostile creatures hunt it (buttons "<callsign> <faction>: hunt / safe", or
-- setCreaturesHunt in a scenario).
--
-- The kraken is a fleet: a body (template "Kraken") and 8 arms (template "Kraken tentacle"), each its own CpuShip with
-- its own hull and bite. An arm can't get farther than ARM_LENGTH from its body, which drags it along; it wanders, now
-- and then lashes at a sub in reach, and throws itself in front of torpedoes heading for the body (see guardKraken).
-- Its fourth mode, guard, also keeps it between the body and the nearest sub. The arms die with the body.
-- spawnKraken(x, y) makes one; a body the GM creates grows its arms within a second.
--
-- Usage: require("creatures.lua") once, call addCreatureGMFunctions() from init() and updateCreatures(delta) from
-- update(delta). Spawn with CpuShip():setTemplate("Shark"):setPosition(x, y); within a second the update makes it
-- a creature (faction, no comms), also when the GM created it under another faction.
require("utils.lua")

local CREATURES_FACTION = "Creatures"
local HOSTILE_FACTION = "Hostile"
-- Templates that always become creatures. A new creature template works without this list if it is spawned with
-- setFaction("Creatures"); list it here so the GM can create it under any faction too.
local CREATURE_TEMPLATES = {
    ["Fish school"] = true, ["Shark"] = true, ["Kraken"] = true, ["Kraken tentacle"] = true, ["Leviathan"] = true
}
-- EE's default order, roaming, leaves a creature without weapons standing still; these wander about instead.
local WANDERING_TEMPLATES = {["Fish school"] = true}
local FLEE_DISTANCE = 6000      -- a fleeing creature swims on until the nearest player sub is this far away
local WANDER_DISTANCE = 1500    -- how far a wandering creature swims before it picks a new spot
local WANDER_TIME = 60          -- seconds after which it gives up on a spot: rock may be in the way
local UPDATE_INTERVAL = 1       -- seconds between behaviour updates
-- An electrified hull reaches a creature this far from the sub, or as far as the creature can bite if that is more.
local SHOCK_RANGE = 300         -- as PlayerSpaceship::hull_discharge_range
local SHOCK_BITE_MARGIN = 60    -- a bite lands from its range plus half the sub's radius (beamWeapon.cpp)
local SHOCK_SEARCH = 1000       -- beyond the longest bite (the leviathan's 750)

-- Placeholder sounds, played on the main screen, softer with distance: <name>-passive.wav when one is near,
-- <name>-attack.wav while one attacks. Replace the files to change a sound; a creature that isn't listed is silent.
local CREATURE_SOUNDS = {
    ["Fish school"] = "sfx/customFrontier/creature-fish", ["Shark"] = "sfx/customFrontier/creature-shark",
    ["Kraken"] = "sfx/customFrontier/creature-kraken", ["Kraken tentacle"] = "sfx/customFrontier/creature-kraken",
    ["Leviathan"] = "sfx/customFrontier/creature-leviathan"
}
local PASSIVE_SOUND_RANGE = 2500
local PASSIVE_SOUND_INTERVAL = 30   -- seconds
local ATTACK_SOUND_RANGE = 1200
local ATTACK_SOUND_INTERVAL = 8     -- seconds
local FAINTEST_SOUND = 15           -- volume in percent at the edge of the range

-- The kraken (balance is a first guess; the arm's speed and bite are in customFrontier_Creatures.lua).
-- Large homing torpedoes it takes to kill an arm. Each does 35 damage (homing_damage in
-- src/spaceObjects/missiles/homingMissile.cpp, times 2 for large).
local TENTACLE_TORPEDO_HITS = 1
local TENTACLE_HULL = TENTACLE_TORPEDO_HITS * 35    -- arms have no shields; hull 0 destroys them
local TENTACLE_FLIGHT_SPEED = 120   -- arms of a fleeing body speed up from the template's 60 to keep up
local KRAKEN_FLIGHT_SPEED = 80     -- a fleeing body jets away backwards, like a squid: faster than a sub (60)
local KRAKEN_ARMS = 8
local ARM_FAN = 70              -- idle arms trail within this many degrees of the head's direction, like a squid's
local ARM_LENGTH = 1700         -- an arm's reach: it can't get farther from its body, which drags it along
local RECOIL_CLEARANCE = 300    -- recoiling arms curl past a sub at this distance, or they would shove it along
local TUCK_DISTANCE = 600       -- a recoiling arm pulls in to this far from the body's centre (radius 450, an arm's 80)
local GUARD_INTERVAL = 0.25     -- seconds between guard updates: torpedoes are fast
local TORPEDO_WATCH = 4000      -- how far from the body the arms look out for torpedoes
local GUARD_DISTANCE = 650      -- guard point from the body's centre (its radius is 450, an arm's 80)
local GUARD_SPACING = 200       -- metres between arms standing guard side by side (an arm is 160 across)
local STUCK_SPEED = 10          -- an idle arm slower than this is jammed against another: it picks a new spot
local LASH_CHANCE = 0.03        -- chance per second that an idle arm lashes at a sub within reach
local LASH_TIME = 8             -- seconds a lash lasts
local TORPEDO_TYPES = {HomingMissile = true, Nuke = true, EMPMissile = true}
local FLY_BLIND = "Fly towards (ignore all)"    -- CpuShip:getOrder() strings
local IDLE = "Idle"

local updateTimer = 0
local huntButtons = nil     -- labels of the GM's hunt buttons; nil until addCreatureGMFunctions
local guardTimer = 0
local krakens = {}  -- {body = CpuShip, tentacles = {CpuShip, ...}} per kraken

local function isCreature(object)
    return object.typeName == "CpuShip"
        and (object:getFaction() == CREATURES_FACTION or CREATURE_TEMPLATES[object:getTypeName()] ~= nil
            or object.creature_ready == true)
end

local function isHostile(creature)
    return creature:getFaction() == HOSTILE_FACTION
end

-- creature_hostile is the side this script last acted on, so noticeFaction only reacts to the GM's changes.
local function setHostile(creature, hostile)
    creature:setFaction(hostile and HOSTILE_FACTION or CREATURES_FACTION)
    creature.creature_hostile = hostile
end

-- huntedOnly leaves out the subs the GM told creatures to leave alone.
local function nearestPlayerSub(creature, huntedOnly)
    local ships = getActivePlayerShips()
    local nearest = nil
    local nearestDistance = math.huge
    for index = 1, #ships do
        local ship = ships[index]
        local range = distance(creature, ship)
        if range < nearestDistance and not (huntedOnly and ship.creature_spared) then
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

local function unitVector(dx, dy)
    local length = math.max(1, math.sqrt(dx * dx + dy * dy))
    return dx / length, dy / length
end

local function swimAwayFrom(creature, threat)
    local x, y = creature:getPosition()
    local threatX, threatY = threat:getPosition()
    local directionX, directionY = unitVector(x - threatX, y - threatY)
    flyTo(creature, x + directionX * FLEE_DISTANCE, y + directionY * FLEE_DISTANCE)
end

--- Turn hostile and attack the nearest hunted player sub; without one, wait for one (keepFighting looks every second).
-- A creature without a bite (a fish school) swims at it instead.
function creatureFight(creature)
    local target = nearestPlayerSub(creature, true)
    setHostile(creature, true)
    if not target then
        creature:orderIdle()
    elseif creature:getBeamWeaponRange(0) > 0 then
        creature:orderAttack(target)
    else
        creature:orderFlyTowardsBlind(target:getPosition())
    end
    setMode(creature, "fight")
end

-- Where a recoiling arm tucks in: close by on its own side, or around the body to the head's side if it is behind.
local function tuckPoint(tentacle, body)
    local x, y = body:getPosition()
    local tentacleX, tentacleY = tentacle:getPosition()
    local angle = math.deg(math.atan(tentacleY - y, tentacleX - x))
    local offset = (angle - body:getRotation() + 180) % 360 - 180
    local turn = math.max(-ARM_FAN, math.min(ARM_FAN, offset)) - offset
    angle = math.rad(angle + math.max(-60, math.min(60, turn)))     -- in steps, or it would run into the body
    return x + math.cos(angle) * TUCK_DISTANCE, y + math.sin(angle) * TUCK_DISTANCE
end

-- A kraken arm recoils in to its body, also when the sub that hurt it is in between; then it curls past the sub.
local function recoil(tentacle)
    local body = tentacle.kraken_body
    local x, y = body:getPosition()
    local tentacleX, tentacleY = tentacle:getPosition()
    local directionX, directionY = unitVector(tentacleX - x, tentacleY - y)
    local goalX, goalY = tuckPoint(tentacle, body)
    local sub = nearestPlayerSub(tentacle)
    if sub then
        local subX, subY = sub:getPosition()
        local ahead = (tentacleX - subX) * directionX + (tentacleY - subY) * directionY
        local aside = (tentacleY - subY) * directionX - (tentacleX - subX) * directionY
        if ahead > 0 and distance(tentacle, body) > distance(sub, body) and math.abs(aside) < RECOIL_CLEARANCE then
            local side = aside < 0 and -RECOIL_CLEARANCE or RECOIL_CLEARANCE
            goalX = subX - directionY * side
            goalY = subY + directionX * side
        end
    end
    flyTo(tentacle, goalX, goalY)
end

--- Turn neutral and swim away from the nearest player sub until it is FLEE_DISTANCE away. A kraken arm recoils to its
-- body instead.
function creatureFlight(creature)
    setHostile(creature, false)
    if creature.kraken_body and creature.kraken_body:isValid() then
        creature.kraken_lash_until = nil
        recoil(creature)
        setMode(creature, "flight")
        return
    end
    local threat = nearestPlayerSub(creature)
    if not threat then
        return
    end
    swimAwayFrom(creature, threat)
    setMode(creature, "flight")
end

--- Turn neutral and stop dead: no orders, no target, so it slows to a halt and passive sonar stops hearing it.
function creatureFreeze(creature)
    setHostile(creature, false)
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
    creature.wander_x = x + random(-WANDER_DISTANCE, WANDER_DISTANCE)
    creature.wander_y = y + random(-WANDER_DISTANCE, WANDER_DISTANCE)
    creature.wander_until = getScenarioTime() + WANDER_TIME
    creature:orderFlyTowardsBlind(creature.wander_x, creature.wander_y)
end

-- Still on its way to its own spot (not somewhere the GM sent it) after WANDER_TIME.
local function cannotReachSpot(creature)
    if not creature.wander_until or getScenarioTime() < creature.wander_until then
        return false
    end
    local x, y = creature:getOrderTargetLocation()
    return math.abs(x - creature.wander_x) < 1 and math.abs(y - creature.wander_y) < 1
end

-- Once per creature, also for ones the GM created from the template list.
local function setUpCreature(creature)
    creature.creature_ready = true
    if not isHostile(creature) then
        creature:setFaction(CREATURES_FACTION)
    end
    creature:setCommsScript("")     -- creatures do not answer hails
end

-- Run a behaviour on a creature; a kraken's body passes it on to its arms.
local function withArms(creature, behaviour)
    behaviour(creature)
    local tentacles = creature.kraken and creature.kraken.tentacles or {}
    for index = 1, #tentacles do
        if tentacles[index]:isValid() then
            behaviour(tentacles[index])
        end
    end
end

-- The GM (or a script) turned a creature hostile or neutral. Hostile: it attacks; a kraken's arms lash out as they did,
-- rather than all biting at once. Neutral: an attack stops.
local function noticeFaction(creature)
    local hostile = isHostile(creature)
    if hostile == (creature.creature_hostile or false) then
        return
    end
    if not hostile then
        creature:orderIdle()
        creature.creature_mode = nil
        creature.kraken_lash_until = nil
    elseif creature.kraken_body then
        creature.creature_mode = nil
    else
        creatureFight(creature)
    end
    creature.creature_hostile = hostile
    if creature.kraken then
        withArms(creature, function(part) part:setFaction(creature:getFaction()) end)
    end
end

local function keepFleeing(creature)
    local threat, range = nearestPlayerSub(creature)
    if threat and range < FLEE_DISTANCE then
        swimAwayFrom(creature, threat)
    end
end

-- A fight outlives its first target: once that is gone or no longer hunted, go for the nearest hunted sub.
-- A fish school has no target (it swims at the sub's last position), so this also keeps it chasing.
local function keepFighting(creature)
    local target = creature:getOrderTarget()
    if not target then
        creatureFight(creature)
    elseif target.creature_spared then
        -- Let go first: ShipAI::updateTarget holds on to its old target under a new attack order, but not when idle.
        creature:orderIdle()
        setMode(creature, "fight")
    end
end

-- The kraken ------------------------------------------------------------------------------------------------------

local function growTentacles(body)
    body.kraken_grown = true    -- once only: a kraken whose arms were all cut off does not grow new ones
    local kraken = {body = body, tentacles = {}}
    local x, y = body:getPosition()
    for index = 1, KRAKEN_ARMS do
        local angle = body:getRotation() + ((index - 0.5) / KRAKEN_ARMS * 2 - 1) * ARM_FAN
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

-- The arms only go for every other torpedo, decided when they first see it (Carlo: blocking nearly all was too hard).
local function willBlock(body, torpedo)
    if torpedo.kraken_block == nil then
        body.kraken_block_next = not body.kraken_block_next
        torpedo.kraken_block = body.kraken_block_next
    end
    return torpedo.kraken_block
end

-- Homing torpedoes to block that will reach the body: aimed at it, or flying straight at it.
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
            if (torpedo:getTarget() == body or (ahead > 0 and miss < GUARD_DISTANCE)) and willBlock(body, torpedo) then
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

-- A fleeing body jets away backwards, its arms trailing behind. Arms are only fast while it flees, so they keep up with
-- it; otherwise they can't always beat a torpedo.
local function matchFlightSpeed(kraken)
    local fleeing = kraken.body.creature_mode == "flight"
    if fleeing == kraken.fleeing then
        return
    end
    kraken.fleeing = fleeing
    local speed = kraken.body:getImpulseMaxSpeed()
    kraken.body:setFliesBackwards(fleeing)
    kraken.body:setImpulseMaxSpeed(speed, fleeing and KRAKEN_FLIGHT_SPEED or speed)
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

local function isLashing(tentacle)
    local sub = tentacle:getOrderTarget()
    return tentacle.kraken_lash_until and getScenarioTime() < tentacle.kraken_lash_until
        and not (sub and sub.creature_spared)
end

-- An arm without orders drifts about near the body and now and then lashes at a sub within reach.
local function idleTentacle(tentacle, body)
    if isLashing(tentacle) then
        return
    end
    local sub, range = nearestPlayerSub(body, true)
    if isHostile(tentacle) and sub and range < ARM_LENGTH and random(0, 1) < LASH_CHANCE then
        tentacle:orderAttack(sub)
        tentacle.kraken_lash_until = getScenarioTime() + LASH_TIME
        return
    end
    local order = tentacle:getOrder()
    local velocityX, velocityY = tentacle:getVelocity()
    local stuck = math.abs(velocityX) + math.abs(velocityY) < STUCK_SPEED
    if tentacle.kraken_lash_until or order == IDLE or order == "Roaming" or stuck then
        tentacle.kraken_lash_until = nil
        local x, y = body:getPosition()
        local angle = math.rad(body:getRotation() + random(-ARM_FAN, ARM_FAN))
        local reach = random(GUARD_DISTANCE, ARM_LENGTH * 0.7)
        tentacle:orderFlyTowardsBlind(x + math.cos(angle) * reach, y + math.sin(angle) * reach)
    end
end

-- An arm is attached: one at the end of its reach is held there, whatever its mode, so a body that moves on drags it
-- along. Runs every frame, or the arms would jerk.
local function holdArms(kraken)
    if not kraken.body:isValid() then
        return
    end
    local x, y = kraken.body:getPosition()
    for index = 1, #kraken.tentacles do
        local tentacle = kraken.tentacles[index]
        if tentacle:isValid() and distance(tentacle, x, y) > ARM_LENGTH then
            local tentacleX, tentacleY = tentacle:getPosition()
            local directionX, directionY = unitVector(tentacleX - x, tentacleY - y)
            tentacle:setPosition(x + directionX * ARM_LENGTH, y + directionY * ARM_LENGTH)
            tentacle.kraken_returning = true
        end
    end
end

-- An arm that reached its limit swims back until it is half as far, keeping its mode.
local function pullBack(tentacle, body)
    if distance(tentacle, body) < ARM_LENGTH / 2 then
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

-- A recoiled arm stays tucked in until its body is safe, then drifts about again.
local function keepRecoiling(tentacle, body)
    local threat, range = nearestPlayerSub(body)
    if threat and range < FLEE_DISTANCE then
        recoil(tentacle)
    else
        if body.creature_mode ~= "flight" then
            tentacle.creature_mode = nil    -- the body is safe and calm: defend it again
        end
        idleTentacle(tentacle, body)
    end
end

local function updateTentacle(tentacle, body)
    local mode = tentacle.creature_mode
    if mode == "flight" then
        keepRecoiling(tentacle, body)
        return
    end
    if mode == "freeze" or tentacle.kraken_guarding or pullBack(tentacle, body) then
        return
    end
    if mode == "fight" then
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
        and (order == IDLE or order == "Roaming" or cannotReachSpot(creature)) then
        wander(creature)
    end
end

local function updateCreature(creature)
    if not creature.creature_ready then
        setUpCreature(creature)
    end
    if creature:getTypeName() == "Kraken" and not creature.kraken_grown then
        growTentacles(creature)
    end
    noticeFaction(creature)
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
    keepBehaviour(creature, order)
end

-- A sub electrified its hull: creatures in reach turn neutral and flee. Hitting any part of a kraken repels all of it.
local function shockCreatures(ship)
    local x, y = ship:getPosition()
    local nearby = getObjectsInRadius(x, y, SHOCK_SEARCH)
    for index = 1, #nearby do
        local object = nearby[index]
        if object:isValid() and isCreature(object)
            and distance(object, ship) <= math.max(SHOCK_RANGE, object:getBeamWeaponRange(0) + SHOCK_BITE_MARGIN) then
            local body = object.kraken_body
            withArms(body and body:isValid() and body or object, creatureFlight)
        end
    end
end

local function watchDischarges()
    local ships = getActivePlayerShips()
    for index = 1, #ships do
        local ship = ships[index]
        local count = ship:getHullDischargeCount()
        if ship.creature_discharge_count and ship.creature_discharge_count ~= count then
            shockCreatures(ship)
        end
        ship.creature_discharge_count = count
    end
end

local function isAttacking(creature)
    return isHostile(creature) and creature:getOrder() ~= IDLE
        and (creature.creature_mode == "fight" or creature.kraken_lash_until ~= nil)
end

-- The sound of the nearest creature within range that has one and passes the test, and how loud it is.
local function nearestSound(ship, range, test)
    local x, y = ship:getPosition()
    local nearby = getObjectsInRadius(x, y, range)
    local sound = nil
    local nearestDistance = math.huge
    for index = 1, #nearby do
        local object = nearby[index]
        if isCreature(object) and CREATURE_SOUNDS[object:getTypeName()] and test(object)
            and distance(object, ship) < nearestDistance then
            sound = CREATURE_SOUNDS[object:getTypeName()]
            nearestDistance = distance(object, ship)
        end
    end
    return sound, math.max(FAINTEST_SOUND, 100 * (1 - nearestDistance / range))
end

-- An attack is heard at once and repeats while it lasts; otherwise a creature nearby is heard now and then.
local function playCreatureSounds(ship)
    local now = getScenarioTime()
    if now >= (ship.creature_attack_sound_at or 0) then
        local sound, volume = nearestSound(ship, ATTACK_SOUND_RANGE, isAttacking)
        if sound then
            ship:playSoundOnMainScreen(sound .. "-attack.wav", volume)
            ship.creature_attack_sound_at = now + ATTACK_SOUND_INTERVAL
            ship.creature_passive_sound_at = now + PASSIVE_SOUND_INTERVAL
        end
    end
    if now >= (ship.creature_passive_sound_at or 0) then
        local sound, volume = nearestSound(ship, PASSIVE_SOUND_RANGE, function(creature)
            return creature.creature_mode ~= "freeze"
        end)
        if sound then
            ship:playSoundOnMainScreen(sound .. "-passive.wav", volume)
            ship.creature_passive_sound_at = now + PASSIVE_SOUND_INTERVAL
        end
    end
end

--- Whether hostile creatures attack this player sub (they do unless told otherwise).
function setCreaturesHunt(sub, hunted)
    sub.creature_spared = not hunted
    updateTimer = 0     -- act on it, and show it on the button, next frame
end

-- One GM button per player sub, with its callsign, faction and state; clicking it switches.
local function refreshHuntButtons()
    if not huntButtons then
        return
    end
    local ships = getActivePlayerShips()
    local labels = {}
    for index = 1, #ships do
        local state = ships[index].creature_spared and _("buttonGM", "safe") or _("buttonGM", "hunt")
        labels[index] = string.format("%s %s: %s", ships[index]:getCallSign(), ships[index]:getFaction(), state)
    end
    if table.concat(labels, "|") == table.concat(huntButtons, "|") then
        return
    end
    for index = 1, #huntButtons do
        removeGMFunction(huntButtons[index])
    end
    for index = 1, #ships do
        local sub = ships[index]
        addGMFunction(labels[index], function()
            setCreaturesHunt(sub, sub.creature_spared == true)
        end)
    end
    huntButtons = labels
end

function updateCreatures(delta)
    watchDischarges()
    for index = 1, #krakens do
        holdArms(krakens[index])
    end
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
    refreshHuntButtons()
    local objects = getAllObjects()
    for index = 1, #objects do
        local object = objects[index]
        if object:isValid() and isCreature(object) then
            updateCreature(object)
        end
    end
    local ships = getActivePlayerShips()
    for index = 1, #ships do
        playCreatureSounds(ships[index])
    end
end

-- A behaviour given to a kraken's body goes to its arms too.
local function applyToSelection(selection, behaviour)
    for index = 1, #selection do
        local object = selection[index]
        if isCreature(object) then
            withArms(object, behaviour)
        end
    end
end

--- GM buttons that act on the creatures among the selected objects.
-- Each callback reads a global first: EE needs a callback's first upvalue to be its environment (_ENV).
function addCreatureGMFunctions()
    huntButtons = {}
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
