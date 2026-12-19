-- The "Active Sonar" toggle for the submarine conversion: while it is on, the ship pings by itself. The scope and what
-- passive sonar hears are drawn in C++ (GuiSonarView, SonarScreen), as are the ping sounds (ImpulseSound).
--
-- Usage: require("sonar_system.lua"), then enableSonarSystem(ship)
-- for each sub, and call updateSonar(delta) from the scenario's update(delta).

-- An automatic ping waits this many cooldowns after the last ping, so Sonar can ping in between.
local AUTO_PING_COOLDOWNS = 2
local SONAR_STATION = "Science"

local sonarShips = {}

local function refreshSonarButton(ship)
    -- Only player ships have stations to show a button on.
    if ship.typeName ~= "PlayerSpaceship" then
        return
    end
    ship:removeCustom("active_sonar")
    local caption = ship.sonar_active and _("sonar", "Active Sonar: ON") or _("sonar", "Active Sonar: OFF")
    ship:addCustomButton(SONAR_STATION, "active_sonar", caption, function()
        ship.sonar_active = not ship.sonar_active
        ship.sonar_timer = ship:getSonarPingCooldown()
        refreshSonarButton(ship)
    end)
end

function enableSonarSystem(ship)
    if ship.sonar_enabled then
        return
    end
    ship.sonar_enabled = true
    ship.sonar_active = false
    ship.sonar_timer = 0
    ship.sonar_ping_count = ship:getSonarPingCount()
    table.insert(sonarShips, ship)
    refreshSonarButton(ship)
end

function updateSonar(delta)
    for index = #sonarShips, 1, -1 do
        local ship = sonarShips[index]
        if not ship:isValid() then
            table.remove(sonarShips, index)
        else
            ship.sonar_timer = ship.sonar_timer - delta
            if ship:getSonarPingCount() ~= ship.sonar_ping_count then
                ship.sonar_ping_count = ship:getSonarPingCount()
                ship.sonar_timer = AUTO_PING_COOLDOWNS * ship:getSonarPingCooldown()
            end
            if ship.sonar_active and ship.sonar_timer <= 0 then
                ship:sonarPing()
            end
        end
    end
end
