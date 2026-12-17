-- Sea creatures: CpuShips of the "Creatures" faction, with templates in shiptemplates/customFrontier_Creatures.lua.
-- The sonar draws each creature in its own look, picked from the template's radar trace (creature_fish.png and so on).
-- This file gives scenarios and the GM three behaviours: fight (attack the nearest player sub), flight (swim away
-- from it) and freeze (stop dead, so passive sonar no longer hears it). A GM order from the right-click menu ends them.
--
-- Usage: require("creatures.lua") once, call addCreatureGMFunctions() from init() and updateCreatures(delta) from
-- update(delta). Spawn with CpuShip():setTemplate("Shark"):setPosition(x, y); within a second the update makes it
-- a creature (faction, no comms), also when the GM created it under another faction.
require("utils.lua")

local CREATURES_FACTION = "Creatures"
-- Templates that always become creatures. A new creature template works without this list if it is spawned with
-- setFaction("Creatures"); list it here so the GM can create it under any faction too.
local CREATURE_TEMPLATES = {["Fish school"] = true, ["Shark"] = true, ["Kraken"] = true, ["Leviathan"] = true}
-- EE's default order, roaming, leaves a creature without weapons standing still; these wander about instead.
local WANDERING_TEMPLATES = {["Fish school"] = true}
local FLEE_DISTANCE = 6000      -- a fleeing creature swims on until the nearest player sub is this far away
local WANDER_DISTANCE = 1500    -- how far a wandering creature swims before it picks a new spot
local UPDATE_INTERVAL = 1       -- seconds between behaviour updates

local updateTimer = 0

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

local function swimAwayFrom(creature, threat)
    local x, y = creature:getPosition()
    local threatX, threatY = threat:getPosition()
    local dx = x - threatX
    local dy = y - threatY
    local length = math.max(1, math.sqrt(dx * dx + dy * dy))
    creature:orderFlyTowardsBlind(x + dx / length * FLEE_DISTANCE, y + dy / length * FLEE_DISTANCE)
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
        creature.creature_order = creature:getOrder()
    end
end

-- A fight outlives its first target: once that is gone, go for the nearest sub again.
-- A fish school has no target (it swims at the sub's last position), so this also keeps it chasing.
local function keepFighting(creature)
    if not creature:getOrderTarget() then
        creatureFight(creature)
    end
end

local function updateCreature(creature)
    if not creature.creature_ready then
        setUpCreature(creature)
    end
    local order = creature:getOrder()
    if creature.creature_mode and order ~= creature.creature_order then
        creature.creature_mode = nil
    end
    if creature.creature_mode == "flight" then
        keepFleeing(creature)
    elseif creature.creature_mode == "fight" then
        keepFighting(creature)
    elseif not creature.creature_mode and WANDERING_TEMPLATES[creature:getTypeName()]
        and (order == "Idle" or order == "Roaming") then
        wander(creature)
    end
end

function updateCreatures(delta)
    updateTimer = updateTimer - delta
    if updateTimer > 0 then
        return
    end
    updateTimer = UPDATE_INTERVAL
    local objects = getAllObjects()
    for index = 1, #objects do
        local object = objects[index]
        if isCreature(object) then
            updateCreature(object)
        end
    end
end

local function applyToSelection(selection, behaviour)
    for index = 1, #selection do
        local object = selection[index]
        if isCreature(object) then
            behaviour(object)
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
end
