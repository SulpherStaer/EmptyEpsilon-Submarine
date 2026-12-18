-- Human structures: SpaceStations that stand still and that nothing can dock with. The GM creates them from the
-- Create list. The radar trace image is the structure's shape on the sonar, its front to the right; the model's radius
-- (model_data_customFrontier.lua) is its size. A hull of 0 makes it scenery that nothing can destroy.
-- Subs and torpedoes pass over "Wreck" and "Pipeline" (liesOnFloor in src/spaceObjects/spaceStation.cpp).

local function structureTemplate(name, localeName, model)
    local template = ShipTemplate():setName(name):setLocaleName(localeName):setType("station")
    template:setClass(_("class", "Structure"), localeName)
    template:setModel(model):setRadarTrace(model .. ".png"):setHull(0)
    return template
end

structureTemplate("Wreck", _("structure", "Wreck"), "structure_wreck")
    :setDescription(_("structure", "A sunken ship, broken in two."))

structureTemplate("Container", _("structure", "Container"), "structure_container")
    :setDescription(_("structure", "A cargo container. One torpedo destroys it."))
    :setHull(30)    -- a sub's torpedo does 35 damage (homingMissile.cpp)

structureTemplate("Base", _("structure", "Base"), "structure_base")
    :setDescription(_("structure", "An underwater base: domes joined by corridors."))

structureTemplate("Base entrance", _("structure", "Base entrance"), "structure_entrance")
    :setDescription(_("structure", "The way into a base inside the rock. Put it against a wall, doors to the water."))

structureTemplate("Pipeline", _("structure", "Pipeline"), "structure_pipeline")
    :setDescription(_("structure", "A stretch of pipeline. Put several in line for a longer one."))
