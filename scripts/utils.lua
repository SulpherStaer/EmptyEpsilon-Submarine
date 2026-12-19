--- General functions for scenario scripts. Load them with require("utils.lua").

-- Distance between two points. Each point is an object or a pair of coordinates:
--
-- distance(obj1, obj2)
-- distance(obj, x, y)
-- distance(x, y, obj)
-- distance(x1, y1, x2, y2)
--
--   Example:
--     rock1 = Asteroid():setPosition(-100, 100)
--     distance(rock1, 0, 100) -- Returns 100
function distance(a, b, c, d)
    local x1, y1, x2, y2
    x1, y1, x2, y2 = _fourArgumentsIntoCoordinates(a, b, c, d)
    local xd, yd = (x1 - x2), (y1 - y2)
    return math.sqrt(xd * xd + yd * yd)
end

-- Rotation from the first point to the second, in degrees from 0 to 360. 0 points right on the GM screen, 90 down.
-- Takes the same arguments as distance().
--
--   Example:
--     rock1 = Asteroid():setPosition(-100, 100)
--     angleRotation(rock1, 0, 100) -- Returns 0.0
function angleRotation(a, b, c, d)
    local x1, y1, x2, y2
    x1, y1, x2, y2 = _fourArgumentsIntoCoordinates(a, b, c, d)

    local dx = x2-x1
    local dy = y2-y1
    local d = math.atan2(dy,dx)*180/math.pi
    return d%360
end

-- Heading from the first point to the second, in degrees from 0 to 360. 0 points up on the GM screen, 90 right.
-- Takes the same arguments as distance().
--
--   Example:
--     rock1 = Asteroid():setPosition(-100, 100)
--     angleHeading(rock1, 0, 100) -- Returns 90.0
function angleHeading(a, b, c, d)
    local d = angleRotation(a, b, c, d)
    d = d+90
    return d%360
end

-- Returns the x and y of a vector with the given angle and length.
--
-- vectorFromAngle(angle, length, angle_is_heading)
--   angle: In degrees. A rotation, so 0 points right.
--   length: 1000 = 1U.
--   angle_is_heading (optional): If true, the angle is a heading, so 0 points up.
--
-- Example:
--     x, y = vectorFromAngle(45, 1000)
--     x, y = vectorFromAngle(45, 1000, true)
function vectorFromAngle(angle, length, angle_is_heading)
    if angle_is_heading ~= nil and angle_is_heading == true then
        angle=angle-90
    end
    return math.cos(angle / 180 * math.pi) * length, math.sin(angle / 180 * math.pi) * length
end

-- Moves an object to the given angle and distance from a point, and returns the object.
--
-- setCirclePos(obj, x, y, angle, distance, angle_is_heading)
--   x, y: The point to measure from.
--   angle, distance, angle_is_heading: As for vectorFromAngle().
--
-- Example: put an asteroid 10000 units from 100, -100 at a heading of 45 degrees:
--     setCirclePos(Asteroid(), 100, -100, 45, 10000, true)
function setCirclePos(obj, x, y, angle, distance, angle_is_heading)
    local dx, dy = vectorFromAngle(angle, distance, angle_is_heading)
    return obj:setPosition(x + dx, y + dy)
end

-- Creates objects along a line, optionally in several rows and with random offsets.
--
-- createObjectsOnLine(x1, y1, x2, y2, spacing, object_type, rows, chance, randomize)
--   x1, y1: Starting coordinates
--   x2, y2: Ending coordinates
--   spacing: The distance between objects in a row, and between rows.
--   object_type: The function that creates an object, such as Mine.
--   rows (optional): Defaults to 1. The rows are centred on the line.
--   chance (optional): The chance in percent that each object is created. Defaults to 100.
--   randomize (optional): Moves each object by up to this distance along x and y. Defaults to 0.
--
--   Examples: a mine field of 4 rows, with mines 1U apart:
--     createObjectsOnLine(0, 0, 10000, 0, 1000, Mine, 4)
--   An irregular asteroid field:
--     createObjectsOnLine(0, 0, 10000, 0, 300, Asteroid, 4, 100, 800)
function createObjectsOnLine(x1, y1, x2, y2, spacing, object_type, rows, chance, randomize)
    if rows == nil then
        rows = 1
    end
    if chance == nil then
        chance = 100
    end
    if randomize == nil then
        randomize = 0
    end
    local d = distance(x1, y1, x2, y2)
    local xd = (x2 - x1) / d
    local yd = (y2 - y1) / d
    for cnt_x = 0, d, spacing do
        for cnt_y = 0, (rows - 1) * spacing, spacing do
            local px = x1 + xd * cnt_x + yd * (cnt_y - (rows - 1) * spacing * 0.5) + random(-randomize, randomize)
            local py = y1 + yd * cnt_x - xd * (cnt_y - (rows - 1) * spacing * 0.5) + random(-randomize, randomize)
            if random(0, 100) < chance then
                object_type():setPosition(px, py)
            end
        end
    end
end

-- Copies every key that table A lacks from table B, also in nested tables. Use it to fill in defaults.
function mergeTables(table_a, table_b)
    for key, value in pairs(table_b) do
        if table_a[key] == nil then
            table_a[key] = value
        elseif type(table_a[key]) == "table" and type(value) then
            mergeTables(table_a[key], value)
        end
    end
end

-- Creates the given amount of object_type, dist_min to dist_max away from (x0, y0).
function placeRandomAroundPoint(object_type, amount, dist_min, dist_max, x0, y0)
    for n = 1, amount do
        local r = random(0, 360)
        local distance = random(dist_min, dist_max)
        local x = x0 + math.cos(r / 180 * math.pi) * distance
        local y = y0 + math.sin(r / 180 * math.pi) * distance
        object_type():setPosition(x, y)
    end
end

-- Places objects in irregular clusters, as Perlin noise spreads them, in an area of x_grids by y_grids sectors around
-- (x, y). density and perlin_z control the number of objects. Sensible values for perlin_z are 0.1 to 0.5.
--
-- Example: an asteroid field of 10 by 10 sectors:
--     placeRandomObjects(Asteroid, 30, 0.3, 0, 0, 10, 10)
function placeRandomObjects(object_type, density, perlin_z, x, y, x_grids, y_grids)
    require("perlin_noise.lua")
    perlin:load()

    -- Side of a sector
    local grid_size = 20000

    local perlin_magic_z = perlin_z

    -- Perlin noise is not random, so pick a random spot in it.
    local perlin_section_i = random(0, 1000)
    local perlin_section_j = random(0, 1000)

    for i = 1, x_grids do
        for j = 1, y_grids do
            -- Roughly 0 to 0.6
            local intensity = (perlin:noise(i + perlin_section_i, j + perlin_section_j, perlin_magic_z) + perlin_magic_z)

            -- Cubed, so that objects form clusters
            intensity = intensity * intensity * intensity

            if (intensity > 0) then
                local nr_of_objects = intensity * density
                local x_start = ((i - x_grids / 2) * grid_size) + x
                local y_start = ((j - x_grids / 2) * grid_size) + y

                placeRandomAroundPoint(object_type, nr_of_objects, 0, grid_size / 1.5, x_start, y_start)
            end
        end
    end
end

-- Returns x1, y1, x2, y2 for each of the four ways to call distance().
function _fourArgumentsIntoCoordinates(a, b, c, d)
    local x1, y1 = 0, 0
    local x2, y2 = 0, 0
    if type(a) == "table" and type(b) == "table" then
        x1, y1 = a:getPosition()
        x2, y2 = b:getPosition()
    elseif type(a) == "table" and type(b) == "number" and type(c) == "number" then
        x1, y1 = a:getPosition()
        x2, y2 = b, c
    elseif type(a) == "number" and type(b) == "number" and type(c) == "table" then
        x1, y1 = a, b
        x2, y2 = c:getPosition()
    elseif type(a) == "number" and type(b) == "number" and type(c) == "number" and type(d) == "number" then
        x1, y1 = a, b
        x2, y2 = c, d
    else
        print(type(a), type(b), type(c), type(d))
        error("_fourArgumentsIntoCoordinates() function used incorrectly", 2)
    end
    return x1, y1, x2, y2
end

-- Converts seconds to hh:mm:ss. Leaves out the hours, or hours and minutes, when they are zero.
function formatTime(seconds)
    local str = ""
    local minutes = math.floor(seconds / 60) % 60
    local hours = math.floor(seconds / 60 / 60)
    seconds = math.floor(seconds % 60)
    if hours > 0 then
        str = string.format("%02.f:%02.f:%02.f", hours, minutes, seconds)
    elseif minutes > 0 then
        str = string.format("%02.f:%02.f", minutes, seconds)
    else
        str = string.format("%02.f", seconds)
    end
    return str
end
