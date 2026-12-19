-- The "Active Sonar" toggle for the submarine conversion: while it is on, the ship pings by itself. The scope and what
-- passive sonar hears are drawn in C++ (GuiSonarView, SonarScreen), as are the ping sounds (ImpulseSound).
--
-- Usage: require("sonar_system.lua"), then enableSonarSystem(ship)
-- for each sub, and call updateSonar(delta) from the scenario's update(delta).

local SONAR_PING_INTERVAL = 12          -- seconds between automatic pings while active sonar is on
local SONAR_STATION = "Science"

local sonarShips = {}

local function refreshSonarButton(ship)
    -- Only player ships have stations to show a button on.
    if ship.typeName ~= "PlayerSpaceship" then
        return
    end
    ship:removeCustom("active_sonar_on")
    ship:removeCustom("active_sonar_off")
    -- Single Pilot looks for the first name, to switch it off for silent running (singlePilotScreen.cpp).
    local name = ship.sonar_active and "active_sonar_on" or "active_sonar_off"
    local caption = ship.sonar_active and _("sonar", "Active Sonar: ON") or _("sonar", "Active Sonar: OFF")
    ship:addCustomButton(SONAR_STATION, name, caption, function()
        ship.sonar_active = not ship.sonar_active
        ship.sonar_timer = 0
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
    table.insert(sonarShips, ship)
    refreshSonarButton(ship)
end

function updateSonar(delta)
    for index = #sonarShips, 1, -1 do
        local ship = sonarShips[index]
        if not ship:isValid() then
            table.remove(sonarShips, index)
        elseif ship.sonar_active then
            ship.sonar_timer = ship.sonar_timer - delta
            if ship.sonar_timer <= 0 then
                ship.sonar_timer = SONAR_PING_INTERVAL
                ship:sonarPing()
            end
        end
    end
end
