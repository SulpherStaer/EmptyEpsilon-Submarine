-- Sea creatures: CpuShips of the "Creatures" faction, with templates in shiptemplates/customFrontier_Creatures.lua.
-- The sonar draws each creature in its own look, picked from the template's radar trace (creature_fish.png and so on).
--
-- Creatures are neutral. They wander about near where they were put, and swim away when they are hurt. Only the GM
-- makes one attack: the fight button, or the "Hostile" faction (the faction selector, or setFaction in a scenario).
-- A hostile creature hunts player subs within HUNT_RANGE and rams them: it charges, hits for a percentage of the
-- sub's full hull (the GM's "Ram" buttons), swims off and charges again. Back to "Creatures" makes it stop, and
-- so does a sub that electrifies its hull (shockCreatures): every creature in reach turns neutral and flees.
-- Fish, jellyfish, mantas and whales are peaceful: they never turn hostile. Mantas and whales visit a sub that comes
-- close; jellyfish drift in the wake of whatever moves past them. Killing a creature that isn't hostile makes a sad
-- sound.
--
-- The GM's buttons: fight, flight (swim away from the nearest sub) and freeze (stop dead, so passive sonar no longer
-- hears it). A GM right-click order ends them; a hostile creature hunts again once it has carried that order out.
--
-- The kraken is a fleet: a body (template "Kraken") and its arms (template "Kraken tentacle"), each its own CpuShip
-- with its own hull, and each rams. An arm can't get farther than ARM_LENGTH from its body, which drags it along; it
-- wanders, now and then lashes at a sub in reach, and throws itself in front of torpedoes heading for the body (see
-- guardKraken). Its fourth mode, guard, also keeps it between the body and the nearest sub. The arms die with the body.
-- spawnKraken(x, y) makes one; a body the GM creates grows its arms within a second.
--
-- Usage: require("creatures.lua") once, call addCreatureGMFunctions() from init() and updateCreatures(delta) from
-- update(delta). Spawn with CpuShip():setTemplate("Shark"):setPosition(x, y); within a second the update makes it
-- a creature (faction, no comms), also when the GM created it under another faction. That also sets its onDestruction
-- callback (the dying sound), replacing one that the scenario gave it.
require("utils.lua")

local CREATURES_FACTION = "Creatures"
local HOSTILE_FACTION = "Hostile"
local SOUND_FOLDER = "sfx/customFrontier/"
-- What each creature template does. A template that isn't listed works too, if it is spawned with
-- setFaction("Creatures"); list it here so the GM can create it under any faction.
--   sound:    placeholder sounds, played on the main screen. <sound>-passive.wav when one is near, <sound>-attack.wav
--             while one attacks, <sound>-death.wav when one that isn't hostile is killed. Replace the files to change
--             a sound; without this it is silent.
--   varies:   each time its sound is higher or deeper (SOUND_PITCH), so one recording doesn't get stale
--   attacks:  how many attack sounds it has, if more than one: the others are <sound>-attack-2.wav, -3 and so on
--   carries:  its call is heard up to FAR_SOUND_RANGE, whatever else is near
--   silent:   it only has the dying sound
--   peaceful: never turns hostile, so it never attacks (and needs no attack sound)
--   visits:   comes to swim beside a sub that gets close, then goes home
--   coy:      sings only beside the sub it visits: farther off it passes for a submarine on the sonar, and its song
--             would give it away
--   calls:    now and then its call sounds like a sonar ping and sets off a sub's alarm (SpaceShip::call_heard_range)
--   shields:  can chase a wary creature away from the sub it visits (mayShield)
--   wary:     flees from a creature that shields its prey
--   drifts:   goes where the water pushes it instead of wandering
--   lurks:    stays where it is while its order is Idle, instead of wandering
local CREATURE_KINDS = {
    ["Fish school"] = {sound = "creature-fish", peaceful = true},
    ["Shark"] = {sound = "creature-shark", wary = true},
    ["Kraken"] = {sound = "creature-kraken", varies = true, attacks = 4, lurks = true},
    ["Kraken tentacle"] = {sound = "creature-kraken", varies = true, attacks = 4},
    ["Leviathan"] = {sound = "creature-leviathan", varies = true, carries = true},
    ["Jellyfish"] = {sound = "creature-jellyfish", silent = true, peaceful = true, drifts = true},
    ["Manta ray"] = {sound = "creature-manta", peaceful = true, visits = true},
    ["Whale"] = {sound = "creature-whale", peaceful = true, visits = true, coy = true, calls = true, shields = true}
}
local OTHER_KIND = {}

local FLEE_DISTANCE = 6000      -- a fleeing creature swims on until the nearest player sub is this far away
local ARRIVAL_MARGIN = 150      -- how far a creature coasts on after it reached its goal
local WANDER_DISTANCE = 1500    -- how far from its home a wandering creature swims
local WANDER_TIME = 60          -- seconds after which it gives up on a spot: rock may be in the way
local UPDATE_INTERVAL = 1       -- seconds between behaviour updates
local STEER_INTERVAL = 0.25     -- seconds between steering updates: ramming, visits, drifting, kraken arms on guard

-- Ramming (balance is a first guess)
local HUNT_RANGE = 3000         -- a hostile creature notices a player sub this close
local LOSE_RANGE = 4000         -- and gives up once it is this far away
local RAM_PERCENT = 1           -- damage per hit, in percent of the sub's full hull, until the GM changes it
local RAM_STEPS = {0, 0.5, 1, 2, 3, 5, 10, 15, 20, 30, 50}  -- what the GM's "Ram" buttons step through
local RAM_SOUND = SOUND_FOLDER .. "creature-ram"     -- .wav, and -2.wav up to -<RAM_SOUNDS>.wav
local RAM_SOUNDS = 5
local RAM_PITCH = {0.85, 1.1}
-- What has a hull to ram: player subs, and what the GM orders a creature to attack.
local RAMMABLE = {PlayerSpaceship = true, CpuShip = true, SpaceStation = true}
local RAM_MARGIN = 20           -- a hit counts from this much water between creature and sub
local RAM_PAUSE = 5             -- shortest time in seconds between two hits by one creature
local RUN_UP_TIME = 5           -- it swims off for about this many seconds at its own speed, then turns to charge again
local BACK_OFF_ANGLE = 60       -- it veers off this many degrees to the side, so it never has to turn right around
local BACK_OFF_LIMIT = 30       -- seconds after which it charges again anyway: rock may be in the way

-- An electrified hull reaches a creature this far from the sub, or one this close to touching it if that is more.
local SHOCK_RANGE = 300         -- as PlayerSpaceship::hull_discharge_range
local SHOCK_GAP = 80
local SHOCK_SEARCH = 1000       -- beyond the reach to the largest creature (the leviathan: 500 + 140 + 80)

-- Visits by mantas and whales
local VISIT_RANGE = 1500        -- a sub this close gets a visit
local VISIT_GAP = 120           -- metres of water between the sub and its visitor
local VISIT_TIME = 40           -- seconds it stays beside the sub
local VISIT_LIMIT = 90          -- seconds after which it goes home, also if it never caught up with the sub
local VISIT_PAUSE = 180         -- seconds at home before the next visit
local SHIELD_RANGE = 1500       -- a hunter this close to the sub can make a shielding visitor step in
local SHIELD_REACH = 250        -- a hunter this close to the shield flees
local CALL_PAUSE = {45, 90}     -- shortest and longest time in seconds between two calls, also of a kind that carries
local SLOW_SUB = 15             -- a visitor circles a sub slower than this instead of swimming beside it

-- Jellyfish
local WAKE_RANGE = 800          -- how close something has to pass to push a jellyfish
local WAKE_SPEED = 10           -- what moves slower than this leaves no wake
local WAKE_ALONG = 0.7          -- share of the passer's speed that carries the jellyfish along, right next to it
local WAKE_ASIDE = 0.4          -- and that pushes it out of the way
local WAKE_GRIP = 0.3           -- how much of the way to the wake's speed it gets per steering update
local WAKE_FADE = 0.03          -- and how fast it slows down again once the water is calm
local CURRENT_SPEED = 5         -- drift in calm water
local TOP_DRIFT = 80

local DEATH_SOUND_RANGE = 5000  -- the sub that killed a creature hears it die at any distance, other subs within this
local PASSIVE_SOUND_RANGE = 2500
local PASSIVE_SOUND_INTERVAL = 30   -- seconds
local FAR_SOUND_RANGE = 9000
local FAINTEST_FAR_SOUND = 50       -- volume in percent at that distance: it has to carry over the engine
local ATTACK_SOUND_RANGE = 1200
local ATTACK_SOUND_PAUSE = {7, 14}  -- shortest and longest time in seconds between two attack sounds
local SOUND_PITCH = {0.65, 1.2}     -- lowest and highest; 1 is as recorded, lower is also slower
local FAINTEST_SOUND = 15           -- volume in percent at the edge of the range

-- The kraken (balance is a first guess; the arm's speed is in customFrontier_Creatures.lua).
-- Large homing torpedoes it takes to kill an arm. Each does 35 damage (homing_damage in
-- src/spaceObjects/missiles/homingMissile.cpp, times 2 for large).
local TENTACLE_TORPEDO_HITS = 1
local TENTACLE_HULL = TENTACLE_TORPEDO_HITS * 35
local TENTACLE_FLIGHT_SPEED = 120   -- arms of a fleeing body speed up from the template's 60 to keep up
local KRAKEN_FLIGHT_SPEED = 80     -- a fleeing body jets away backwards, like a squid: faster than a sub (60)
local KRAKEN_ARMS = 8
local ARM_FAN = 70              -- idle arms trail within this many degrees of the head's direction, like a squid's
local ARM_LENGTH = 1700         -- an arm's reach: it can't get farther from its body, which drags it along
local RECOIL_CLEARANCE = 300    -- recoiling arms curl past a sub at this distance, or they would shove it along
local TUCK_DISTANCE = 600       -- a recoiling arm pulls in to this far from the body's centre (radius 450, an arm's 80)
local TORPEDO_WATCH = 4000      -- how far from the body the arms look out for torpedoes
local GUARD_DISTANCE = 650      -- guard point from the body's centre (its radius is 450, an arm's 80)
local GUARD_SPACING = 200       -- metres between arms standing guard side by side (an arm is 160 across)
local STUCK_SPEED = 10          -- an idle arm slower than this is jammed against another: it picks a new spot
local LASH_CHANCE = 0.03        -- chance per second that an idle arm lashes at a sub within reach
local LASH_TIME = 8             -- seconds a lash lasts
local TORPEDO_TYPES = {HomingMissile = true}
local FLY_BLIND = "Fly towards (ignore all)"    -- CpuShip:getOrder() strings
local IDLE = "Idle"
local ROAMING = "Roaming"
-- Orders that leave a creature free to wander, and those that leave a hostile one free to hunt and a visitor to visit.
local WANDER_ORDERS = {[IDLE] = true, [ROAMING] = true}
local FREE_ORDERS = {[IDLE] = true, [ROAMING] = true, ["Defend Location"] = true, ["Defend Target"] = true,
    ["Stand Ground"] = true}

local updateTimer = 0
local steerTimer = 0
local ramButtons = nil  -- labels of the GM's "Ram" buttons; nil until addCreatureGMFunctions
local krakens = {}      -- {body = CpuShip, tentacles = {CpuShip, ...}} per kraken
local steered = {}      -- creatures that need steering updates: ramming, visiting or drifting

local function kindOf(creature)
    return CREATURE_KINDS[creature:getTypeName()] or OTHER_KIND
end

local function isCreature(object)
    return object.typeName == "CpuShip"
        and (object:getFaction() == CREATURES_FACTION or CREATURE_KINDS[object:getTypeName()] ~= nil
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

local function nearestPlayerSub(creature)
    local ships = getActivePlayerShips()
    local nearest = nil
    local nearestDistance = math.huge
    for index = 1, #ships do
        local range = distance(creature, ships[index])
        if range < nearestDistance then
            nearest = ships[index]
            nearestDistance = range
        end
    end
    return nearest, nearestDistance
end

local function endMode(creature)
    creature.creature_mode = nil
    creature.ram_prey = nil
    creature.ram_ready_at = nil
end

-- The mode lasts while the creature keeps the order it gave; any other order (from the GM) ends it.
local function setMode(creature, mode)
    endMode(creature)
    creature.creature_mode = mode
    creature.creature_order = creature:getOrder()
end

-- Steer without ending the mode.
local function flyTo(creature, x, y)
    creature:orderFlyTowardsBlind(x, y)
    creature.creature_order = FLY_BLIND
    creature.goal_x = x
    creature.goal_y = y
end

-- Whether the creature still carries out what this script told it. A blind flight that arrived turns idle by itself
-- (src/ai/ai.cpp); an idle creature anywhere else was told so by the GM.
local function keepsOrder(creature)
    local order = creature:getOrder()
    if creature.creature_order ~= FLY_BLIND then
        return order == creature.creature_order
    elseif order == IDLE then
        return distance(creature, creature.goal_x, creature.goal_y) < creature:getRadius() + ARRIVAL_MARGIN
    end
    local x, y = creature:getOrderTargetLocation()
    return order == FLY_BLIND and math.abs(x - creature.goal_x) < 1 and math.abs(y - creature.goal_y) < 1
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

-- The sub a hostile creature goes for: the one the GM told it to attack, else the nearest in range. An arm only goes
-- for what it can reach from its body.
local function findPrey(creature)
    local center = creature
    local limit = creature.ram_prey and LOSE_RANGE or HUNT_RANGE
    if creature.kraken_body then
        center = creature.kraken_body
        limit = ARM_LENGTH
    end
    local chosen = creature.creature_prey
    if chosen and chosen:isValid() and (center == creature or distance(center, chosen) < limit) then
        return chosen
    end
    local prey, range = nearestPlayerSub(center)
    if prey and range < limit then
        return prey
    end
end

--- Turn hostile and hunt: ram what the GM picked (prey: a ship or station, can be left out), else the nearest player
-- sub within HUNT_RANGE, else wait for one to come that close. Does nothing to a peaceful creature.
function creatureFight(creature, prey)
    if kindOf(creature).peaceful then
        return
    end
    setHostile(creature, true)
    creature.creature_prey = prey
    local target = findPrey(creature)
    if target then
        flyTo(creature, target:getPosition())
    else
        creature:orderIdle()
    end
    setMode(creature, "fight")
    creature.ram_prey = target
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
        recoil(creature)
        setMode(creature, "flight")
        return
    end
    local threat = nearestPlayerSub(creature)
    if not threat then
        endMode(creature)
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
        creature.goal_x, creature.goal_y = creature:getOrderTargetLocation()
        setMode(creature, "guard")
    end
end

local function swimToSpot(creature, x, y)
    creature.spot_x = x
    creature.spot_y = y
    creature.spot_until = getScenarioTime() + WANDER_TIME
    flyTo(creature, x, y)
end

-- Swim about near home, which is where the creature was when it started wandering.
local function wander(creature)
    if not creature.home_x then
        creature.home_x, creature.home_y = creature:getPosition()
        creature.spot_x = nil
    end
    local underWay = creature:getOrder() == FLY_BLIND and creature.spot_x == creature.goal_x
        and creature.spot_y == creature.goal_y and getScenarioTime() < creature.spot_until
    if not underWay then
        swimToSpot(creature, creature.home_x + random(-WANDER_DISTANCE, WANDER_DISTANCE),
            creature.home_y + random(-WANDER_DISTANCE, WANDER_DISTANCE))
    end
end

local function loudness(range, limit)
    return math.max(FAINTEST_SOUND, 100 * (1 - range / limit))
end

-- The engine calls this when damage destroys a creature, not when the GM or a script removes it. Killing one that isn't
-- hostile is heard in full by the sub that did it. Reads a global first: EE needs a callback's first upvalue to be its
-- environment (_ENV).
local function dieSadly(creature, killer)
    local ships = getActivePlayerShips()
    if isHostile(creature) then
        return
    end
    local sound = SOUND_FOLDER .. kindOf(creature).sound .. "-death.wav"
    for index = 1, #ships do
        local ship = ships[index]
        local range = ship == killer and 0 or distance(ship, creature)
        if range < DEATH_SOUND_RANGE then
            ship:playSoundOnMainScreen(sound, loudness(range, DEATH_SOUND_RANGE))
        end
    end
end

-- Once per creature, also for ones the GM created from the template list.
local function setUpCreature(creature)
    creature.creature_ready = true
    if not isHostile(creature) then
        creature:setFaction(CREATURES_FACTION)
    end
    creature:setCommsScript("")     -- creatures do not answer hails
    creature.creature_hull = creature:getHull()
    if kindOf(creature).sound and creature:getTypeName() ~= "Kraken tentacle" then  -- losing an arm is no tragedy
        creature:onDestruction(dieSadly)
    end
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

-- Hurt while neutral: it flees, and stays neutral. A kraken flees as one, apart from arms the GM put on guard.
local function scare(creature)
    local body = creature.kraken_body
    withArms(body and body:isValid() and body or creature, function(part)
        if part.creature_mode ~= "guard" then
            creatureFlight(part)
        end
    end)
end

local function noticeHurt(creature)
    local hull = creature:getHull()
    local hurt = hull < creature.creature_hull
    creature.creature_hull = hull
    if hurt and not isHostile(creature) then
        scare(creature)
    end
end

-- The GM (or a script) turned a creature hostile or neutral. Hostile: it attacks; a kraken's arms lash out now and
-- then, rather than all ramming at once. Neutral: an attack stops. A peaceful creature goes straight back to neutral.
local function noticeFaction(creature)
    local hostile = isHostile(creature)
    if hostile == (creature.creature_hostile or false) then
        return
    end
    if kindOf(creature).peaceful then
        setHostile(creature, false)
        return
    end
    if not hostile then
        creature:orderIdle()
        endMode(creature)
    elseif creature.kraken_body then
        endMode(creature)
    else
        creatureFight(creature)
    end
    creature.creature_hostile = hostile
    if creature.kraken then
        withArms(creature, function(part) part:setFaction(creature:getFaction()) end)
    end
end

-- The GM gave an order: attack means ram that target until it is gone, anything else ends the mode. Where the creature
-- ends up becomes its home.
local function noticeOrder(creature)
    if creature:getOrder() == "Attack" then
        local target = creature:getOrderTarget()
        creatureFight(creature, target and RAMMABLE[target.typeName] and target or nil)
    elseif creature.creature_mode and not keepsOrder(creature) then
        endMode(creature)
        creature.home_x = nil
    end
end

-- The GM dragged the creature somewhere else: that is its home now.
local function noticeDrag(creature)
    local x, y = creature:getPosition()
    local forward, reverse = creature:getImpulseMaxSpeed()
    if creature.last_x and distance(x, y, creature.last_x, creature.last_y)
        > math.max(forward, reverse, TOP_DRIFT) * UPDATE_INTERVAL * 1.5 + 20 then
        creature.home_x, creature.home_y, creature.spot_x = x, y, nil
    end
    creature.last_x = x
    creature.last_y = y
end

-- Swim on until no sub is near, then settle down there.
local function keepFleeing(creature)
    local threat, range = nearestPlayerSub(creature)
    if threat and range < FLEE_DISTANCE then
        swimAwayFrom(creature, threat)
    else
        endMode(creature)
        creature:orderIdle()
        creature.home_x = nil
    end
end

-- Ramming -----------------------------------------------------------------------------------------------------------

-- After a hit: veer off to the side it is already turned to, for a run-up.
local function backOff(creature, prey)
    local x, y = creature:getPosition()
    local preyX, preyY = prey:getPosition()
    local away = math.deg(math.atan(y - preyY, x - preyX))
    local side = (creature:getRotation() - away + 180) % 360 - 180 < 0 and -1 or 1
    local angle = math.rad(away + side * BACK_OFF_ANGLE)
    local runUp = creature:getImpulseMaxSpeed() * RUN_UP_TIME
    local reach = distance(creature, prey) - creature:getGapTo(prey) + runUp
    creature.ram_ready_at = getScenarioTime() + RAM_PAUSE
    flyTo(creature, preyX + math.cos(angle) * reach, preyY + math.sin(angle) * reach)
end

-- Until it arrived at the end of its run-up.
local function isBackingOff(creature)
    local now = getScenarioTime()
    return creature.ram_ready_at ~= nil and (now < creature.ram_ready_at
        or (creature:getOrder() ~= IDLE and now < creature.ram_ready_at + BACK_OFF_LIMIT))
end

-- One of a sound's recordings (name.wav, name-2.wav and so on): each in turn, so a repeat is as far off as it can be.
local function pickRecording(ship, name, count)
    local heard = ship.creature_heard_recordings or {}
    local pick = (heard[name] or irandom(1, count)) % count + 1
    heard[name] = pick
    ship.creature_heard_recordings = heard
    return name .. (pick > 1 and "-" .. pick or "") .. ".wav"
end

local function ram(creature, prey)
    if creature.kraken_body and creature.creature_mode ~= "fight" then
        creature.ram_prey = nil     -- one hit ends a lash; the arm drifts off to a new spot
        creature.arm_x = nil
    else
        backOff(creature, prey)
    end
    local x, y = creature:getPosition()
    creature.rammed_sub = prey
    creature.rammed_at = getScenarioTime()
    local damage = prey:getHullMax() * (creature.ram_percent or RAM_PERCENT) / 100
    if prey.typeName == "PlayerSpaceship" then
        local sound = pickRecording(prey, RAM_SOUND, RAM_SOUNDS)
        prey:playPitchedSoundOnMainScreen(sound, 100, random(RAM_PITCH[1], RAM_PITCH[2]))
        prey:lightCollisionLamp()
    end
    if damage > 0 then
        prey:takeDamage(damage, "kinetic", x, y)    -- last: it can destroy the sub
    end
end

local function steerRam(creature)
    local prey = creature.ram_prey
    if not prey:isValid() or not keepsOrder(creature) then
        creature.ram_prey = nil
        return
    end
    if creature.kraken_guarding or creature.kraken_returning or isBackingOff(creature) then
        return
    end
    creature.ram_ready_at = nil
    if creature:getGapTo(prey) <= RAM_MARGIN then
        ram(creature, prey)
    else
        flyTo(creature, prey:getPosition())
    end
end

-- Visits ------------------------------------------------------------------------------------------------------------

local function swimHome(creature)
    creature.visit_next = getScenarioTime() + VISIT_PAUSE
    swimToSpot(creature, creature.home_x, creature.home_y)
    setMode(creature, "wander")
end

-- A wary creature that rammed the sub after this time and is on its way to it again.
local function nearestHunter(sub, since)
    local nearest = nil
    local nearestDistance = SHIELD_RANGE
    for index = 1, #steered do
        local hunter = steered[index]
        if hunter:isValid() and hunter.ram_prey == sub and kindOf(hunter).wary and not isBackingOff(hunter)
            and hunter.rammed_sub == sub and hunter.rammed_at > since and distance(hunter, sub) < nearestDistance then
            nearest = hunter
            nearestDistance = distance(hunter, sub)
        end
    end
    return nearest
end

-- Once in its life, for a sub that lies still, once the creature has come beside it.
local function mayShield(creature, sub)
    local velocityX, velocityY = sub:getVelocity()
    return kindOf(creature).shields and not creature.has_shielded and creature.visit_met
        and math.abs(velocityX) + math.abs(velocityY) < SLOW_SUB
end

local function shield(creature, hunter)
    creature.visit_until = creature.visit_limit
    if creature:getGapTo(hunter) > SHIELD_REACH then
        flyTo(creature, hunter:getPosition())
        return
    end
    creature.has_shielded = true
    creatureFlight(hunter)
end

-- Beside a moving sub on the side the creature is on, a little ahead so it keeps up; around one that lies still. From
-- farther off it heads for where the sub will be.
local function steerVisit(creature)
    local sub = creature.visit_sub
    if not sub:isValid() or not keepsOrder(creature) then
        return
    end
    local hunter = mayShield(creature, sub) and nearestHunter(sub, creature.visit_met)
    if hunter then
        shield(creature, hunter)
        return
    end
    local x, y = creature:getPosition()
    local subX, subY = sub:getPosition()
    local velocityX, velocityY = sub:getVelocity()
    local gap = creature:getGapTo(sub)
    local beside = distance(creature, sub) - gap + VISIT_GAP + 2 * math.max(0, VISIT_GAP - gap)
    if gap < VISIT_GAP * 3 and not creature.visit_met then
        creature.visit_met = getScenarioTime()
        creature.visit_until = math.min(creature.visit_until, getScenarioTime() + VISIT_TIME)
    end
    if math.abs(velocityX) + math.abs(velocityY) < SLOW_SUB then
        local angle = math.atan(y - subY, x - subX) + math.rad(60)
        flyTo(creature, subX + math.cos(angle) * beside * 1.3, subY + math.sin(angle) * beside * 1.3)
        return
    end
    local directionX, directionY = unitVector(velocityX, velocityY)
    local side = (y - subY) * directionX - (x - subX) * directionY < 0 and -1 or 1
    local lead = creature:getRadius() + 100 + math.max(0, gap - VISIT_GAP * 3)
    flyTo(creature, subX + directionX * lead - directionY * side * beside,
        subY + directionY * lead + directionX * side * beside)
end

local function startVisit(creature, sub)
    local now = getScenarioTime()
    if not creature.home_x then
        creature.home_x, creature.home_y = creature:getPosition()
    end
    creature.visit_sub = sub
    creature.visit_met = nil
    creature.visit_limit = now + VISIT_LIMIT
    creature.visit_until = creature.visit_limit
    flyTo(creature, sub:getPosition())
    setMode(creature, "visit")
    local kind = kindOf(creature)
    if kind.sound and not kind.silent and not kind.coy then
        sub:playSoundOnMainScreen(SOUND_FOLDER .. kind.sound .. "-passive.wav", 100)     -- its greeting
        sub.creature_passive_sound_at = now + PASSIVE_SOUND_INTERVAL
    end
end

local function keepVisiting(creature)
    local sub = creature.visit_sub
    if not sub:isValid() or getScenarioTime() >= creature.visit_until or distance(creature, sub) > VISIT_RANGE * 2 then
        swimHome(creature)
    end
end

local function isDueForVisit(creature)
    return kindOf(creature).visits and getScenarioTime() >= (creature.visit_next or 0)
end

-- Drifting ----------------------------------------------------------------------------------------------------------

-- The push of everything moving past: along with it, and out of its way, weaker with distance.
local function wakeAt(creature)
    local x, y = creature:getPosition()
    local nearby = getObjectsInRadius(x, y, WAKE_RANGE)
    local pushX = 0
    local pushY = 0
    for index = 1, #nearby do
        local object = nearby[index]
        local velocityX, velocityY = object:getVelocity()
        local speed = math.sqrt(velocityX * velocityX + velocityY * velocityY)
        local drifter = object.typeName == "CpuShip" and kindOf(object).drifts     -- they don't push each other
        if speed > WAKE_SPEED and not drifter then
            local objectX, objectY = object:getPosition()
            local asideX, asideY = unitVector(x - objectX, y - objectY)
            local strength = math.max(0, 1 - distance(creature, object) / WAKE_RANGE)
            pushX = pushX + (velocityX * WAKE_ALONG + asideX * speed * WAKE_ASIDE) * strength
            pushY = pushY + (velocityY * WAKE_ALONG + asideY * speed * WAKE_ASIDE) * strength
        end
    end
    return pushX, pushY
end

local function drift(creature)
    if creature.creature_mode == "freeze" then
        creature.drift_x = 0
        creature.drift_y = 0
        creature:setDrift(0, 0)
        return
    end
    local pushX, pushY = wakeAt(creature)
    local grip = (pushX ~= 0 or pushY ~= 0) and WAKE_GRIP or WAKE_FADE
    creature.current_angle = (creature.current_angle or random(0, 360)) + random(-5, 5)
    local angle = math.rad(creature.current_angle)
    local driftX = creature.drift_x or 0
    local driftY = creature.drift_y or 0
    driftX = driftX + (pushX + math.cos(angle) * CURRENT_SPEED - driftX) * grip
    driftY = driftY + (pushY + math.sin(angle) * CURRENT_SPEED - driftY) * grip
    local slowdown = math.min(1, TOP_DRIFT / math.max(1, math.sqrt(driftX * driftX + driftY * driftY)))
    creature.drift_x = driftX * slowdown
    creature.drift_y = driftY * slowdown
    creature:setDrift(creature.drift_x, creature.drift_y)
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

--- A kraken at x, y: its body with its arms around it. Returns the body.
function spawnKraken(x, y)
    local body = CpuShip():setTemplate("Kraken"):setPosition(x, y)
    setUpCreature(body)
    growTentacles(body)
    return body
end

-- Drop dead arms from the list; when the body is gone, the arms die with it. Losing an arm hurts a neutral kraken (see
-- scare), unless the arm was on guard. Returns false for a dead kraken.
local function pruneKraken(kraken)
    local living = {}
    local hurt = false
    for index = 1, #kraken.tentacles do
        local tentacle = kraken.tentacles[index]
        if tentacle:isValid() then
            if kraken.body:isValid() then
                living[#living + 1] = tentacle
            else
                tentacle:destroy()
            end
        elseif tentacle.creature_mode ~= "guard" then
            hurt = true
        end
    end
    kraken.tentacles = living
    if hurt and kraken.body:isValid() and not isHostile(kraken.body) then
        scare(kraken.body)
    end
    return kraken.body:isValid()
end

-- The arms only go for every other torpedo, decided when they first see it (blocking nearly all was too hard).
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
            tentacle.ram_prey = nil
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
-- it; otherwise they can't always beat a torpedo. Only the fleeing body has a reverse speed.
local function matchFlightSpeed(kraken)
    local fleeing = kraken.body.creature_mode == "flight"
    if fleeing == kraken.fleeing then
        return
    end
    kraken.fleeing = fleeing
    local speed = kraken.body:getImpulseMaxSpeed()
    kraken.body:setFliesBackwards(fleeing)
    kraken.body:setImpulseMaxSpeed(speed, fleeing and KRAKEN_FLIGHT_SPEED or 0)
    for index = 1, #kraken.tentacles do
        local tentacle = kraken.tentacles[index]
        if fleeing then
            tentacle.kraken_normal_speed = tentacle.kraken_normal_speed or tentacle:getImpulseMaxSpeed()
            tentacle:setImpulseMaxSpeed(TENTACLE_FLIGHT_SPEED, 0)
        elseif tentacle.kraken_normal_speed then
            tentacle:setImpulseMaxSpeed(tentacle.kraken_normal_speed, 0)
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

-- Swim from one spot near the body to the next. The spot is kept relative to the body, so it moves along with it.
local function driftAbout(tentacle, body)
    local velocityX, velocityY = tentacle:getVelocity()
    local stuck = math.abs(velocityX) + math.abs(velocityY) < STUCK_SPEED
    if not tentacle.arm_x or stuck or tentacle:getOrder() ~= FLY_BLIND then
        local angle = math.rad(body:getRotation() + random(-ARM_FAN, ARM_FAN))
        local reach = random(GUARD_DISTANCE, ARM_LENGTH * 0.7)
        tentacle.arm_x = math.cos(angle) * reach
        tentacle.arm_y = math.sin(angle) * reach
    end
    local x, y = body:getPosition()
    flyTo(tentacle, x + tentacle.arm_x, y + tentacle.arm_y)
end

-- An arm without a mode drifts about near the body and now and then lashes at a sub within reach: one charge, one hit.
-- It leaves an order from the GM alone.
local function idleTentacle(tentacle, body)
    if not keepsOrder(tentacle) and not WANDER_ORDERS[tentacle:getOrder()] then
        return
    end
    if tentacle.ram_prey and getScenarioTime() < tentacle.kraken_lash_until then
        return
    end
    tentacle.ram_prey = nil
    local prey = isHostile(tentacle) and findPrey(tentacle)
    if prey and random(0, 1) < LASH_CHANCE then
        flyTo(tentacle, prey:getPosition())
        tentacle.ram_prey = prey
        tentacle.kraken_lash_until = getScenarioTime() + LASH_TIME
        return
    end
    driftAbout(tentacle, body)
end

local function rememberPosition(object)
    object.frame_x, object.frame_y = object:getPosition()
end

-- The GM dragged the body: the arm keeps its place beside it, and so does the spot it was swimming to. Counted from the
-- last frame, so it comes out the same if the arm was selected too or the body bumped into it.
local function bringArm(tentacle, movedX, movedY)
    local ours = tentacle:getOrder() == FLY_BLIND and keepsOrder(tentacle)
    if tentacle.frame_x then
        tentacle:setPosition(tentacle.frame_x + movedX, tentacle.frame_y + movedY)
    end
    if tentacle.goal_x then
        tentacle.goal_x = tentacle.goal_x + movedX
        tentacle.goal_y = tentacle.goal_y + movedY
        if ours then
            flyTo(tentacle, tentacle.goal_x, tentacle.goal_y)
        end
    end
end

-- An arm at the end of its reach is held there, whatever its mode.
local function leashArm(tentacle, x, y)
    if distance(tentacle, x, y) > ARM_LENGTH then
        local tentacleX, tentacleY = tentacle:getPosition()
        local directionX, directionY = unitVector(tentacleX - x, tentacleY - y)
        tentacle:setPosition(x + directionX * ARM_LENGTH, y + directionY * ARM_LENGTH)
        tentacle.kraken_returning = true
    end
end

-- The arms are attached, so a body that swims on drags them along. A body that moved farther than it can swim was
-- dragged by the GM, and takes its arms with it. Runs every frame, or the arms would jerk.
local function holdArms(kraken, delta)
    if not kraken.body:isValid() then
        return
    end
    local x, y = kraken.body:getPosition()
    local movedX = x - (kraken.body.frame_x or x)
    local movedY = y - (kraken.body.frame_y or y)
    local dragged = math.sqrt(movedX * movedX + movedY * movedY) > KRAKEN_FLIGHT_SPEED * delta * 1.5 + 1
    for index = 1, #kraken.tentacles do
        local tentacle = kraken.tentacles[index]
        if tentacle:isValid() then
            if dragged then
                bringArm(tentacle, movedX, movedY)
            end
            leashArm(tentacle, x, y)
            rememberPosition(tentacle)
        end
    end
    rememberPosition(kraken.body)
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
            endMode(tentacle)   -- the body is safe and calm: defend it again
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
        tentacle.ram_prey = findPrey(tentacle)
        if not tentacle.ram_prey then
            driftAbout(tentacle, body)
        end
    elseif not mode then
        idleTentacle(tentacle, body)
    end
end

-- Creatures ----------------------------------------------------------------------------------------------------

-- Without prey, a hostile creature wanders, or lies in wait if it is a lurker.
local function keepFighting(creature)
    creature.ram_prey = findPrey(creature)
    if creature.ram_prey then
        return
    end
    creature.ram_ready_at = nil
    if not kindOf(creature).lurks then
        wander(creature)
    elseif creature:getOrder() ~= IDLE then
        creature:orderIdle()
        creature.creature_order = IDLE
    end
end

local function mayWander(creature)
    local order = creature:getOrder()
    local kind = kindOf(creature)
    return not kind.drifts
        and (creature.creature_mode == "wander" or order == ROAMING or (order == IDLE and not kind.lurks))
end

-- Nothing in particular to do: hunt, visit or wander, if its orders leave it free to.
local function keepCalm(creature)
    local order = creature:getOrder()
    if creature.creature_mode ~= "wander" and not FREE_ORDERS[order] then
        return
    end
    if isHostile(creature) then
        if WANDER_ORDERS[order] or findPrey(creature) then
            creatureFight(creature)
        end
        return
    end
    local sub, range = nearestPlayerSub(creature)
    if sub and range < VISIT_RANGE and isDueForVisit(creature) then
        startVisit(creature, sub)
    elseif mayWander(creature) then
        wander(creature)
        setMode(creature, "wander")
    end
end

local function call(creature)
    local now = getScenarioTime()
    if creature.call_at and now >= creature.call_at and creature.creature_mode ~= "freeze" then
        creature:sonarPing()
        creature.call_at = nil
    end
    creature.call_at = creature.call_at or now + random(CALL_PAUSE[1], CALL_PAUSE[2])
end

local MODE_UPDATES = {flight = keepFleeing, fight = keepFighting, visit = keepVisiting, wander = keepCalm,
    freeze = function() end}

local function updateCreature(creature)
    if not creature.creature_ready then
        setUpCreature(creature)
    end
    if creature:getTypeName() == "Kraken" and not creature.kraken_grown then
        growTentacles(creature)
    end
    noticeFaction(creature)
    noticeOrder(creature)
    noticeHurt(creature)
    if creature.kraken_body then
        if creature.kraken_body:isValid() then    -- a dead body's arms are destroyed on the steering update
            updateTentacle(creature, creature.kraken_body)
        end
        return
    end
    if kindOf(creature).calls then
        call(creature)
    end
    noticeDrag(creature)
    local update = MODE_UPDATES[creature.creature_mode] or keepCalm
    update(creature)
end

local function needsSteering(creature)
    return creature.ram_prey ~= nil or creature.creature_mode == "visit" or kindOf(creature).drifts == true
end

local function steer(creature)
    if not creature:isValid() then
        return
    end
    if creature.ram_prey then
        steerRam(creature)
    elseif creature.creature_mode == "visit" then
        steerVisit(creature)
    elseif kindOf(creature).drifts then
        drift(creature)
    end
end

-- A sub electrified its hull: creatures in reach turn neutral and flee. Hitting any part of a kraken repels all of it.
local function shockCreatures(ship)
    local x, y = ship:getPosition()
    local nearby = getObjectsInRadius(x, y, SHOCK_SEARCH)
    for index = 1, #nearby do
        local object = nearby[index]
        if object:isValid() and isCreature(object)
            and (distance(object, ship) <= SHOCK_RANGE or object:getGapTo(ship) <= SHOCK_GAP) then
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
    return creature.ram_prey ~= nil
end

local function isAudible(creature)
    local kind = kindOf(creature)
    return kind.sound ~= nil and not kind.silent
end

-- The sound of the nearest creature within range that has one and passes the test, how loud it is, at what pitch,
-- and how many attack sounds that creature has.
local function nearestSound(ship, range, test)
    local x, y = ship:getPosition()
    local nearby = getObjectsInRadius(x, y, range)
    local sound = nil
    local pitch = 1
    local attacks = 1
    local nearestDistance = math.huge
    for index = 1, #nearby do
        local object = nearby[index]
        if isCreature(object) and isAudible(object) and test(object)
            and distance(object, ship) < nearestDistance then
            sound = SOUND_FOLDER .. kindOf(object).sound
            pitch = kindOf(object).varies and random(SOUND_PITCH[1], SOUND_PITCH[2]) or 1
            attacks = kindOf(object).attacks or 1
            nearestDistance = distance(object, ship)
        end
    end
    return sound, loudness(nearestDistance, range), pitch, attacks
end

local function isCalling(creature)
    return creature.creature_mode ~= "freeze" and (not kindOf(creature).coy
        or (creature.creature_mode == "visit" and creature.visit_met))
end

-- An attack is heard at once and repeats while it lasts; otherwise a creature nearby is heard now and then.
local function playCreatureSounds(ship)
    local now = getScenarioTime()
    if now >= (ship.creature_attack_sound_at or 0) then
        local sound, volume, pitch, attacks = nearestSound(ship, ATTACK_SOUND_RANGE, isAttacking)
        if sound then
            ship:playPitchedSoundOnMainScreen(pickRecording(ship, sound .. "-attack", attacks), volume, pitch)
            ship.creature_attack_sound_at = now + random(ATTACK_SOUND_PAUSE[1], ATTACK_SOUND_PAUSE[2])
            ship.creature_passive_sound_at = now + PASSIVE_SOUND_INTERVAL
        end
    end
    if now >= (ship.creature_passive_sound_at or 0) then
        local sound, volume, pitch = nearestSound(ship, PASSIVE_SOUND_RANGE, function(creature)
            return isCalling(creature) and not kindOf(creature).carries
        end)
        if sound then
            ship:playPitchedSoundOnMainScreen(sound .. "-passive.wav", volume, pitch)
            ship.creature_passive_sound_at = now + PASSIVE_SOUND_INTERVAL
        end
    end
    if now >= (ship.creature_far_sound_at or 0) then
        local sound, volume, pitch = nearestSound(ship, FAR_SOUND_RANGE, function(creature)
            return isCalling(creature) and kindOf(creature).carries
        end)
        if sound then
            volume = FAINTEST_FAR_SOUND + volume * (100 - FAINTEST_FAR_SOUND) / 100
            ship:playPitchedSoundOnMainScreen(sound .. "-passive.wav", volume, pitch)
            ship.creature_far_sound_at = now + random(CALL_PAUSE[1], CALL_PAUSE[2])
        end
    end
end

-- Run a behaviour on the creatures among the selected objects; a kraken's body passes it on to its arms.
local function applyToSelection(selection, behaviour)
    for index = 1, #selection do
        local object = selection[index]
        if isCreature(object) then
            withArms(object, behaviour)
        end
    end
end

-- The next step up or down from a creature's ram damage.
local function stepRamDamage(creature, up)
    local percent = creature.ram_percent or RAM_PERCENT
    local nextStep = percent
    for index = 1, #RAM_STEPS do
        local step = RAM_STEPS[index]
        if up and step > percent then
            nextStep = step
            break
        elseif not up and step < percent then
            nextStep = step
        end
    end
    creature.ram_percent = nextStep
end

-- "1%", or "1-5%" when the selected creatures differ; nil when none of them can ram.
local function selectedRamDamage()
    local lowest = math.huge
    local highest = -math.huge
    applyToSelection(getGMSelection(), function(creature)
        if not kindOf(creature).peaceful then
            local percent = creature.ram_percent or RAM_PERCENT
            lowest = math.min(lowest, percent)
            highest = math.max(highest, percent)
        end
    end)
    if lowest > highest then
        return nil
    elseif lowest == highest then
        return string.format("%g%%", lowest)
    end
    return string.format("%g-%g%%", lowest, highest)
end

-- While creatures that can ram are selected: two buttons that show their ram damage and change it.
local function refreshRamButtons()
    if not ramButtons then
        return
    end
    local damage = selectedRamDamage()
    local labels = {}
    if damage then
        labels[1] = string.format(_("buttonGM", "Ram %s: more"), damage)
        labels[2] = string.format(_("buttonGM", "Ram %s: less"), damage)
    end
    if table.concat(labels, "|") == table.concat(ramButtons, "|") then
        return
    end
    for index = 1, #ramButtons do
        removeGMFunction(ramButtons[index])
    end
    for index = 1, #labels do
        addGMFunction(labels[index], function()
            local selection = getGMSelection()
            applyToSelection(selection, function(creature) stepRamDamage(creature, index == 1) end)
            steerTimer = 0  -- show it on the buttons next frame
        end)
    end
    ramButtons = labels
end

local function updateKrakens()
    local living = {}
    for index = 1, #krakens do
        if pruneKraken(krakens[index]) then
            living[#living + 1] = krakens[index]
            guardKraken(krakens[index])
        end
    end
    krakens = living
end

local function updateBehaviours()
    local objects = getAllObjects()
    steered = {}
    for index = 1, #objects do
        local object = objects[index]
        if object:isValid() and isCreature(object) then
            updateCreature(object)
            if needsSteering(object) then
                steered[#steered + 1] = object
            end
        end
    end
    local ships = getActivePlayerShips()
    for index = 1, #ships do
        playCreatureSounds(ships[index])
    end
end

function updateCreatures(delta)
    watchDischarges()
    for index = 1, #krakens do
        holdArms(krakens[index], delta)
    end
    steerTimer = steerTimer - delta
    if steerTimer <= 0 then
        steerTimer = STEER_INTERVAL
        updateKrakens()
        for index = 1, #steered do
            steer(steered[index])
        end
        refreshRamButtons()
    end
    updateTimer = updateTimer - delta
    if updateTimer <= 0 then
        updateTimer = UPDATE_INTERVAL
        updateBehaviours()
    end
end

--- GM buttons that act on the creatures among the selected objects.
-- Each callback reads a global first: EE needs a callback's first upvalue to be its environment (_ENV).
function addCreatureGMFunctions()
    ramButtons = {}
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
