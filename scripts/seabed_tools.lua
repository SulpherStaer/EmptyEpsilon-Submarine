-- GM tools that build a seabed on the map while the game runs: draw walls click by click, scatter rocks, undo, and
-- open or save the whole seabed as a picture.
-- Usage: require("seabed_tools.lua") once and call addSeabedGMFunctions() from init().
-- To select, copy, paste or delete one wall, the GM clicks it on the map (src/screens/gm/gameMasterScreen.cpp).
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

local wallPoints = {}   -- the wall being drawn: its points so far
local wallSteps = {}    -- by seabedCheckpoint() number: wallPoints as it was before that step

local function rememberPoints(step)
    local points = {}
    for index = 1, #wallPoints do
        points[index] = wallPoints[index]
    end
    wallSteps[step] = points
    wallSteps[step - 100] = nil     -- seabedCheckpoint() keeps 100 steps (GameGlobalInfo::checkpointSeabed)
end

-- The wall grows as one ridge, so the GM can select, copy and delete it whole.
local function addWallPoint(x, y)
    local step = seabedCheckpoint()
    rememberPoints(step)
    if #wallPoints > 0 then
        seabedUndo()
    end
    wallPoints[#wallPoints + 1] = {x, y}
    local ridge = {}
    for index = 1, #wallPoints do
        ridge[index] = wallPoints[index]
    end
    ridge[#ridge + 1] = WALL_WIDTH
    seabedRidge(table.unpack(ridge))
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
    local step = seabedCheckpoint()
    rememberPoints(step)
    wallPoints = {}
    local added = 0
    local tries = 0
    while added < ROCKS_PER_CLICK and tries < ROCKS_PER_CLICK * 3 do
        tries = tries + 1
        if addRock(x, y) then
            added = added + 1
        end
    end
end

local function undo()
    local number = seabedRestore()
    wallPoints = wallSteps[number or 0] or {}
    wallSteps[number or 0] = nil
end

local pictureButtons = {}   -- the file names shown as buttons while the GM picks one

local function removePictureButtons()
    for index = 1, #pictureButtons do
        removeGMFunction(pictureButtons[index])
    end
    pictureButtons = {}
end

-- The picture is the whole seabed, so it replaces the walls and channels too.
local function openPicture(name)
    removePictureButtons()
    rememberPoints(seabedCheckpoint())
    wallPoints = {}
    seabedClear()
    if seabedImage(name) then
        addGMMessage(string.format(_("msgGM", "Opened %s. \"Seabed: undo\" brings the old seabed back."), name))
    else
        undo()
        addGMMessage(string.format(_("msgGM", "Can't read %s: is it a PNG picture?"), name))
    end
end

local function listPictures()
    onGMClick(nil)      -- a wall tool still active would draw on the new seabed
    removePictureButtons()
    local names = seabedImages()
    if #names == 0 then
        addGMMessage(_("msgGM", "No pictures found. Put PNG files in the game's resources/seabeds folder, or press"
            .. " \"Seabed: save\" to make one. Black is deep, white is rock."))
    end
    for index = 1, #names do
        local name = names[index]
        local caption = "> " .. name
        pictureButtons[index] = caption
        addGMFunction(caption, function()
            assert(name)
            openPicture(name)
        end)
    end
end

local function savePicture()
    local path = seabedSaveImage()
    if path then
        addGMMessage(string.format(_("msgGM", "Saved the seabed as %s. Edit it with any paint program (black is deep,"
            .. " white is rock), then press \"Seabed: open\"."), path))
    else
        addGMMessage(_("msgGM", "Can't write the picture. EmptyEpsilon.log says where it tried."))
    end
end

function addSeabedGMFunctions()
    addGMFunction(_("buttonGM", "Seabed: draw wall"), function()
        onGMClick(addWallPoint)
        wallPoints = {}     -- pressing it again starts a new wall
    end)
    addGMFunction(_("buttonGM", "Seabed: rocks"), function()
        onGMClick(scatterRocks)
    end)
    addGMFunction(_("buttonGM", "Seabed: undo"), undo)
    addGMFunction(_("buttonGM", "Seabed: open"), listPictures)
    addGMFunction(_("buttonGM", "Seabed: save"), savePicture)
end
