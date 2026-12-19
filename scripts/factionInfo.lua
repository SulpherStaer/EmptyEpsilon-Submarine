-- The factions, loaded when a scenario starts. Scenario scripts use the names given to setName(); the screens show the
-- ones given to setLocaleName(). The order matters: an object without setFaction() gets the first faction, and a player
-- sub the second (the PlayerSpaceship constructor).
local neutral = FactionInfo():setName("Independent"):setLocaleName(_("faction", "Neutral"))
neutral:setGMColor(128, 128, 128)

local navy = FactionInfo():setName("Human Navy"):setLocaleName(_("faction", "Navy"))
navy:setGMColor(255, 255, 255)

local enemyNavy = FactionInfo():setName("Kraylor"):setLocaleName(_("faction", "Enemy navy"))
enemyNavy:setGMColor(255, 140, 0)
enemyNavy:setEnemy(navy)

-- Sea creatures: nobody's enemy, so they leave subs alone. Their templates are in
-- shiptemplates/customFrontier_Creatures.lua, their behaviours in creatures.lua.
local creatures = FactionInfo():setName("Creatures"):setLocaleName(_("faction", "Creatures"))
creatures:setGMColor(90, 190, 130)

-- Every sub's enemy. The GM gives it to creatures to make them attack; an electrified hull turns them back.
local hostile = FactionInfo():setName("Hostile"):setLocaleName(_("faction", "Hostile"))
hostile:setGMColor(255, 60, 60)
hostile:setEnemy(neutral)
hostile:setEnemy(navy)
hostile:setEnemy(enemyNavy)
