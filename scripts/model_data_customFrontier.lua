-- Models for the submarine conversion. Loaded from model_data.lua.

-- The submarine's hull. The mesh is about 8.7 x 4.7 x 2.4 units with its origin at a corner,
-- so the render offset moves it back to the centre.
local model = ModelData()
model:setName("testsub")
model:setMesh("mesh/CustomSub/Sub1.obj")
model:setTexture("mesh/CustomSub/Submersive_Atlas.png")
model:setRenderOffset(-4.26, -2.37, -1.21)
model:setScale(30)
model:setRadius(140)
model:setCollisionBox(266, 114)

-- Sea creatures have no mesh: nothing shows them in 3D, the sonar draws them (src/screenComponents/sonarView.cpp).
-- The radius is half the size of the picture on sonar. The box is what subs and torpedoes run into, so it follows the
-- drawn shape; without one it is a circle of that radius.
local CREATURES = {
    creature_fish = {radius = 150},
    creature_shark = {radius = 150, box = {270, 100}},
    creature_kraken = {radius = 450, box = {860, 600}},
    creature_tentacle = {radius = 80},
    creature_leviathan = {radius = 500, box = {900, 250}},
    creature_jellyfish = {radius = 140, box = {226, 140}},
    creature_manta = {radius = 150, box = {190, 260}},
    creature_whale = {radius = 140, box = {266, 114}}
}

-- Structures have no mesh either. Their radius and box work the same way.
local STRUCTURES = {
    structure_wreck = {radius = 180, box = {340, 80}},
    structure_container = {radius = 90, box = {158, 79}},
    structure_base = {radius = 350, box = {560, 560}},
    structure_entrance = {radius = 150, box = {140, 260}},
    structure_pipeline = {radius = 400, box = {800, 60}}
}
for _, group in ipairs({CREATURES, STRUCTURES}) do
    for name, size in pairs(group) do
        local shape = ModelData():setName(name):setRadius(size.radius)
        if size.box then
            shape:setCollisionBox(size.box[1], size.box[2])
        end
    end
end
