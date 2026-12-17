-- Sonar alerts for the submarine conversion: bearing lines for active-sonar contacts and passive
-- detection of enemy pings, shown as custom info on the sonar stations. The scope itself is drawn
-- in C++ (GuiSonarView); a ping here or from the Sonar station's button goes through ship:sonarPing().
--
-- Usage: require("sonar_system.lua"), then enableSonarSystem(ship, {iconExempt = true, playSound = true})
-- for each sub, and call updateSonar(delta) from the scenario's update(delta).
require("utils.lua")

local ACTIVE_SONAR_RANGE = 20000
local SONAR_PING_INTERVAL = 12          -- seconds between automatic pings while active sonar is on
local ACTIVE_ALERT_DURATION = 8
local MAX_ACTIVE_CONTACTS = 6
local SONAR_FADE_DURATION = 6.0         -- seconds for a pinged ship's radar icon to fade out again
local PASSIVE_DETECT_RANGE = 9000       -- how far away an enemy ping is heard
local PASSIVE_ALERT_DURATION = 8
local SONAR_SOUND = "sfx/customFrontier/sonar-ping.wav"
local PASSIVE_SONAR_SOUND = "sfx/customFrontier/passive-ping.wav"
local SONAR_STATIONS = {"Science"}

-- Radar icon frames from fully opaque to fully invisible (resources/radar/sonar_ping_0..5.png).
local ICON_FRAMES = {
    "sonar_ping_0.png",
    "sonar_ping_1.png",
    "sonar_ping_2.png",
    "sonar_ping_3.png",
    "sonar_ping_4.png",
    "sonar_ping_5.png",
}
local ICON_STEPS = #ICON_FRAMES - 1

local sonarShips = {}
local refreshSonarButtons

-- Only player ships have stations to show buttons and alerts on.
local function isPlayerShip(ship)
    return ship.typeName == "PlayerSpaceship"
end

-- Custom element names are ship-wide: without the station suffix, each station would overwrite the last.
local function stationName(name, station)
    return name .. "_" .. station
end

local function addInfo(ship, name, caption, order)
    for index = 1, #SONAR_STATIONS do
        local station = SONAR_STATIONS[index]
        ship:addCustomInfo(station, stationName(name, station), caption, order)
    end
end

local function removeInfo(ship, name)
    for index = 1, #SONAR_STATIONS do
        local station = SONAR_STATIONS[index]
        ship:removeCustom(stationName(name, station))
    end
end

local function bearingTo(fromShip, toShip)
    return math.floor(angleHeading(fromShip, toShip) + 0.5) % 360
end

refreshSonarButtons = function(ship)
    local activeCaption = ship.sonar_active and _("sonar", "Active Sonar: ON") or _("sonar", "Active Sonar: OFF")
    local passiveCaption = ship.sonar_passive_active and _("sonar", "Passive Sonar: ON")
        or _("sonar", "Passive Sonar: OFF")
    for index = 1, #SONAR_STATIONS do
        local station = SONAR_STATIONS[index]
        ship:addCustomButton(station, stationName("sonar_active_toggle", station), activeCaption, function()
            ship.sonar_active = not ship.sonar_active
            if ship.sonar_active then
                ship.sonar_timer = 0.1
            end
            refreshSonarButtons(ship)
        end)
        ship:addCustomButton(station, stationName("sonar_passive_toggle", station), passiveCaption, function()
            ship.sonar_passive_active = not ship.sonar_passive_active
            refreshSonarButtons(ship)
        end, 10)
    end
end

function enableSonarSystem(ship, options)
    if ship.sonar_enabled then
        return
    end
    options = options or {}
    ship.sonar_enabled = true
    ship.sonar_active = false
    ship.sonar_passive_active = true
    ship.sonar_timer = SONAR_PING_INTERVAL
    ship.sonar_last_ping_count = ship:getSonarPingCount()
    ship.sonar_reveal_timer = 0
    ship.sonar_icon_index = ICON_STEPS
    ship.sonar_passive_alert_timer = 0
    ship.sonar_contacts = {}
    ship.sonar_icon_exempt = options.iconExempt or false
    ship.sonar_play_sound = options.playSound or false

    -- Exempt ships keep their template's icon; this script never calls setRadarTrace on them.
    if not ship.sonar_icon_exempt then
        ship:setRadarTrace(ICON_FRAMES[ICON_STEPS + 1])
    end
    table.insert(sonarShips, ship)
    if isPlayerShip(ship) then
        refreshSonarButtons(ship)
    end
end

local function refreshActiveContactDisplay(ship)
    if not isPlayerShip(ship) then
        return
    end
    for index = 1, MAX_ACTIVE_CONTACTS do
        local contact = ship.sonar_contacts[index]
        local name = "active_contact_" .. index
        if contact then
            addInfo(ship, name, _("sonar", "Active sonar contact: bearing ") .. contact.bearing, 20)
        else
            removeInfo(ship, name)
        end
    end
end

local function revealContact(ship, other, contacts)
    if distance(ship, other) > ACTIVE_SONAR_RANGE then
        return
    end
    table.insert(contacts, {bearing = bearingTo(ship, other), timer = ACTIVE_ALERT_DURATION})
    if not other.sonar_icon_exempt then
        other.sonar_reveal_timer = SONAR_FADE_DURATION
    end
end

-- A listener with passive sonar on hears an enemy ping and gets a bearing to the pinger.
local function hearPing(listener, pinger)
    if not listener.sonar_passive_active or listener:isFriendly(pinger) then
        return
    end
    if distance(listener, pinger) > PASSIVE_DETECT_RANGE then
        return
    end
    listener.sonar_passive_alert_timer = PASSIVE_ALERT_DURATION
    if listener.sonar_play_sound then
        playSoundFile(PASSIVE_SONAR_SOUND)
    end
    if isPlayerShip(listener) then
        addInfo(listener, "passive_contact", _("sonar", "Passive contact: bearing ") .. bearingTo(listener, pinger), 30)
    end
end

local function applyPing(ship)
    if ship.sonar_play_sound then
        playSoundFile(SONAR_SOUND)
    end
    local contacts = {}
    for index = 1, #sonarShips do
        local other = sonarShips[index]
        if other ~= ship and other:isValid() then
            revealContact(ship, other, contacts)
            hearPing(other, ship)
        end
    end
    ship.sonar_contacts = contacts
    refreshActiveContactDisplay(ship)
end

-- Pings come from the timer below or from the Sonar station's button; both raise the ping count.
local function processPings(ship)
    local count = ship:getSonarPingCount()
    if count ~= ship.sonar_last_ping_count then
        ship.sonar_last_ping_count = count
        applyPing(ship)
    end
end

local function tickPingTimer(ship, delta)
    if not ship.sonar_active then
        return
    end
    ship.sonar_timer = ship.sonar_timer - delta
    if ship.sonar_timer <= 0 then
        ship.sonar_timer = SONAR_PING_INTERVAL
        ship:sonarPing()
    end
end

local function updateIcon(ship)
    if ship.sonar_icon_exempt then
        return
    end
    local index = ICON_STEPS
    if ship.sonar_reveal_timer > 0 then
        local progress = 1 - (ship.sonar_reveal_timer / SONAR_FADE_DURATION)
        index = math.max(0, math.min(ICON_STEPS, math.floor(progress * ICON_STEPS + 0.5)))
    end
    if index ~= ship.sonar_icon_index then
        ship.sonar_icon_index = index
        ship:setRadarTrace(ICON_FRAMES[index + 1])
    end
end

local function decayContacts(ship, delta)
    local kept = {}
    for index = 1, #ship.sonar_contacts do
        local contact = ship.sonar_contacts[index]
        contact.timer = contact.timer - delta
        if contact.timer > 0 then
            table.insert(kept, contact)
        end
    end
    if #kept ~= #ship.sonar_contacts then
        ship.sonar_contacts = kept
        refreshActiveContactDisplay(ship)
    end
end

local function decayPassiveAlert(ship, delta)
    if ship.sonar_passive_alert_timer <= 0 then
        return
    end
    ship.sonar_passive_alert_timer = ship.sonar_passive_alert_timer - delta
    if ship.sonar_passive_alert_timer <= 0 and isPlayerShip(ship) then
        removeInfo(ship, "passive_contact")
    end
end

local function updateShip(ship, delta)
    decayContacts(ship, delta)
    ship.sonar_reveal_timer = math.max(0, ship.sonar_reveal_timer - delta)
    updateIcon(ship)
    decayPassiveAlert(ship, delta)
end

function updateSonar(delta)
    -- Ships the GM deleted drop out of the list.
    for index = #sonarShips, 1, -1 do
        if not sonarShips[index]:isValid() then
            table.remove(sonarShips, index)
        end
    end
    for index = 1, #sonarShips do
        local ship = sonarShips[index]
        tickPingTimer(ship, delta)
        processPings(ship)
    end
    for index = 1, #sonarShips do
        local ship = sonarShips[index]
        updateShip(ship, delta)
    end
end
