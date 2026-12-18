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
