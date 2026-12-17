-- Factions for the submarine conversion. Loaded at the end of factionInfo.lua, so the upstream factions keep
-- their numbers.

-- Sea creatures (fish, sharks, monsters): every faction's enemy, so the AI treats subs of any side as prey.
-- Creature templates are in shiptemplates/customFrontier_Creatures.lua, their behaviours in creatures.lua.
local creatures = FactionInfo():setName("Creatures"):setLocaleName(_("faction", "Creatures"))
creatures:setGMColor(90, 190, 130)
creatures:setDescription(_("faction",
    [[Whatever lives in the deep: schools of fish, sharks, and things larger and older than any submarine.]]))

local OTHER_FACTIONS = {
    "Independent", "Human Navy", "Kraylor", "Arlenians", "Exuari", "Ghosts", "Ktlitans", "TSN", "USN", "CUF"
}
for index = 1, #OTHER_FACTIONS do
    creatures:setEnemy(getFactionInfo(OTHER_FACTIONS[index]))
end
