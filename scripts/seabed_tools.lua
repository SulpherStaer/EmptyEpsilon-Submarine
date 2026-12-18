-- GM tools that build a seabed on the map while the game runs: draw walls click by click, scatter rocks, undo.
-- Usage: require("seabed_tools.lua") once and call addSeabedGMFunctions() from init(), after the scenario's own
-- seabedRidge and seabedChannel calls (undo takes away what was added last).
--
-- A tool stays active until the GM presses Cancel (bottom left of the GM screen); dragging with the right mouse button
-- still moves the map. Every function handed to addGMFunction or onGMClick uses a global first: EE needs a callback's
-- first upvalue to be its environment (_ENV).

local WALL_WIDTH = 600          -- world units; about 700 of it is rock that blocks subs, creatures and torpedoes
local ROCKS_PER_CLICK = 20
local ROCK_FIELD_RADIUS = 8000  -- rocks land within this distance of the click
local ROCK_WIDTH = {300, 1200}
local ROCK_HEIGHT = {0.4, 1.3}  -- of the seabed's height, cut off at 1; from 0.87 up (about half of them) it is a wall
local ROCK_CLEARANCE = 800      -- rocks keep this far from subs and creatures

local undoSteps = {}    -- per click: how many features it added, and where the wall being drawn ended before it
local wallEnd = nil     -- the wall being drawn continues from here

local function addWallPoint(x, y)
    table.insert(undoSteps, {features = 1, wallEnd = wallEnd})
    seabedRidge(wallEnd or {x, y}, {x, y}, WALL_WIDTH)
    wallEnd = {x, y}
end

local function isClear(x, y, radius)
    local nearby = getObjectsInRadius(x, y, radius + ROCK_CLEARANCE)
    for index = 1, #nearby do
        if nearby[index].typeName == "PlayerSpaceship" or nearby[index].typeName == "CpuShip" then
            return false
        end
    end
    return true
end

-- A rock is a short ridge in a random direction, so it isn't perfectly round. Returns whether it was placed.
local function addRock(centerX, centerY)
    local angle = random(0, 2 * math.pi)
    local reach = ROCK_FIELD_RADIUS * math.sqrt(random(0, 1))   -- the root spreads them evenly over the circle
    local x = centerX + math.cos(angle) * reach
    local y = centerY + math.sin(angle) * reach
    local width = random(ROCK_WIDTH[1], ROCK_WIDTH[2])
    if not isClear(x, y, width * 2) then
        return false
    end
    seabedRidge({x, y}, {x + random(-width, width) / 2, y + random(-width, width) / 2}, width,
        math.min(1, random(ROCK_HEIGHT[1], ROCK_HEIGHT[2])))
    return true
end

local function scatterRocks(x, y)
    local step = {features = 0, wallEnd = nil}
    table.insert(undoSteps, step)
    local added = 0
    local tries = 0
    while added < ROCKS_PER_CLICK and tries < ROCKS_PER_CLICK * 3 do
        tries = tries + 1
        if addRock(x, y) then
            added = added + 1
        end
    end
    step.features = added
    wallEnd = nil
end

function addSeabedGMFunctions()
    addGMFunction(_("buttonGM", "Seabed: draw wall"), function()
        onGMClick(addWallPoint)
        wallEnd = nil   -- pressing it again starts a new wall
    end)
    addGMFunction(_("buttonGM", "Seabed: generate rocks"), function()
        onGMClick(scatterRocks)
    end)
    addGMFunction(_("buttonGM", "Seabed: undo"), function()
        local step = table.remove(undoSteps)
        if step then
            seabedUndo(step.features)
            wallEnd = step.wallEnd
        end
    end)
end
