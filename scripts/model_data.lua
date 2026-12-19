-- A ModelData object contains 3D appearance and SeriousProton physics collision details.
-- This file is loaded when EmptyEpsilon is launched.
-- For details, see the ModelData class in the scripting reference.

-- The submarine build keeps only the models the engine asks for by name (supply drop, artifacts).
-- Ships and creatures add theirs in model_data_customFrontier.lua.
local model = ModelData()
model:setName("ammo_box")
model:setRadius(50)
model:setMesh("mesh/ammo_box.obj")
model:setTexture("mesh/ammo_box.png")
model:setSpecular("mesh/ammo_box_specular.png")
model:setIllumination("mesh/ammo_box_illumination.png")

for number = 1, 8 do
    ModelData():setName("artifact" .. number):setScale(3):setRadius(50)
        :setMesh("mesh/Artifact" .. number .. ".obj"):setTexture("texture/electric_sphere_texture.png")
end

require("model_data_customFrontier.lua")
