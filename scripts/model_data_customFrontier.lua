-- Models for the submarine conversion. Loaded from model_data.lua.

-- Carlo's submarine hull. The mesh is about 8.7 x 4.7 x 2.4 units with its origin at a corner,
-- so the render offset moves it back to the centre.
local model = ModelData()
model:setName("testsub")
model:setMesh("mesh/CustomSub/Sub1.obj")
model:setTexture("mesh/CustomSub/Submersive_Atlas.png")
model:setRenderOffset(-4.26, -2.37, -1.21)
model:setScale(15)
model:setRadius(70)
model:setCollisionBox(130, 70)

-- Sea creatures have no mesh: nothing shows them in 3D, the sonar draws them (src/screenComponents/sonarView.cpp).
-- The radius sets their size on sonar and in collisions.
local CREATURE_RADII = {
    creature_fish = 150, creature_shark = 150, creature_kraken = 450, creature_tentacle = 80, creature_leviathan = 250,
    creature_jellyfish = 80, creature_manta = 150, creature_whale = 250
}
for name, radius in pairs(CREATURE_RADII) do
    ModelData():setName(name):setRadius(radius)
end

-- Structures have no mesh either. The radius is half the size of the radar trace image on sonar; the box is what
-- subs and torpedoes run into, so it follows the drawn shape.
local STRUCTURES = {
    structure_wreck = {radius = 180, box = {340, 80}},
    structure_container = {radius = 50, box = {90, 40}},
    structure_base = {radius = 350, box = {560, 560}},
    structure_entrance = {radius = 150, box = {140, 260}},
    structure_pipeline = {radius = 400, box = {800, 60}}
}
for name, structure in pairs(STRUCTURES) do
    ModelData():setName(name):setRadius(structure.radius):setCollisionBox(structure.box[1], structure.box[2])
end
