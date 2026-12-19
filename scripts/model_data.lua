-- A ModelData object contains 3D appearance and SeriousProton physics collision details.
-- This file is loaded when EmptyEpsilon is launched.
-- For details, see the ModelData class in the scripting reference.

-- The submarine build keeps only the models the engine asks for by name (supply drop, artifacts).
-- Ships and creatures add theirs in model_data_customFrontier.lua.
model = ModelData()
model:setName("ammo_box")
model:setRadius(50)
model:setMesh("mesh/ammo_box.obj")
model:setTexture("mesh/ammo_box.png")
model:setSpecular("mesh/ammo_box_specular.png")
model:setIllumination("mesh/ammo_box_illumination.png")

ModelData():setName("artifact1"):setScale(3):setRadius(50):setMesh("mesh/Artifact1.obj"):setTexture("texture/electric_sphere_texture.png")
ModelData():setName("artifact2"):setScale(3):setRadius(50):setMesh("mesh/Artifact2.obj"):setTexture("texture/electric_sphere_texture.png")
ModelData():setName("artifact3"):setScale(3):setRadius(50):setMesh("mesh/Artifact3.obj"):setTexture("texture/electric_sphere_texture.png")
ModelData():setName("artifact4"):setScale(3):setRadius(50):setMesh("mesh/Artifact4.obj"):setTexture("texture/electric_sphere_texture.png")
ModelData():setName("artifact5"):setScale(3):setRadius(50):setMesh("mesh/Artifact5.obj"):setTexture("texture/electric_sphere_texture.png")
ModelData():setName("artifact6"):setScale(3):setRadius(50):setMesh("mesh/Artifact6.obj"):setTexture("texture/electric_sphere_texture.png")
ModelData():setName("artifact7"):setScale(3):setRadius(50):setMesh("mesh/Artifact7.obj"):setTexture("texture/electric_sphere_texture.png")
ModelData():setName("artifact8"):setScale(3):setRadius(50):setMesh("mesh/Artifact8.obj"):setTexture("texture/electric_sphere_texture.png")

require("model_data_customFrontier.lua")
