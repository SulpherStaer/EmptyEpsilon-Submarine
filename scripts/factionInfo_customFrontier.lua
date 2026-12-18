-- Factions for the submarine conversion. Loaded at the end of factionInfo.lua, so the upstream factions keep
-- their numbers.

-- Sea creatures (fish, sharks, monsters): nobody's enemy, so they leave subs alone (Carlo, 2026-12-18). The GM picks
-- "Hostile" in the faction selector to make the selected ones attack; an electrified hull turns them back.
-- Creature templates are in shiptemplates/customFrontier_Creatures.lua, their behaviours in creatures.lua.
local creatures = FactionInfo():setName("Creatures"):setLocaleName(_("faction", "Creatures"))
creatures:setGMColor(90, 190, 130)
creatures:setDescription(_("faction",
    [[Whatever lives in the deep: schools of fish, sharks, and things larger and older than any submarine.]]))

-- Every sub's enemy. Last, so the other factions keep their numbers.
local hostile = FactionInfo():setName("Hostile"):setLocaleName(_("faction", "Hostile"))
hostile:setGMColor(255, 60, 60)
hostile:setDescription(_("faction", [[Anything that attacks on sight.]]))

local OTHER_FACTIONS = {
    "Independent", "Human Navy", "Kraylor", "Arlenians", "Exuari", "Ghosts", "Ktlitans", "TSN", "USN", "CUF"
}
for index = 1, #OTHER_FACTIONS do
    hostile:setEnemy(getFactionInfo(OTHER_FACTIONS[index]))
end
