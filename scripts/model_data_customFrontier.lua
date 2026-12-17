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
