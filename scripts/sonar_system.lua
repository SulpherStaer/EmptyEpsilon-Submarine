--[[
    Sonar System v3 for underwater EmptyEpsilon conversion. Pure Lua,
    no engine changes required.

    You're handling short/long radar range yourself in your ship
    templates (both fixed at the same small value, e.g. 1000) - this
    script never touches radar range at all.

    ACTIVE SONAR (toggle button on the Sonar tab):
      - Every SONAR_PING_INTERVAL seconds, pings out to ACTIVE_SONAR_RANGE
        (default 20000 - deliberately far beyond your visible radar
        circle).
      - For every contact the ping reaches, you get an on-screen line:
        "Active sonar contact: bearing NNN" - bearing only, not a
        position. Multiple simultaneous contacts get their own line
        (up to MAX_ACTIVE_CONTACTS), and each clears itself out after
        ACTIVE_ALERT_DURATION seconds.
      - Separately, every ship the ping reaches also gets its radar
        trace icon flashed to fully opaque, then faded back down to
        transparent over SONAR_FADE_DURATION seconds. Since your radar
        range is tiny, this is only visible for contacts that are ALSO
        within your radar circle - it's pure flavor for close-range
        contacts to sell the "ping" feeling, not how you find distant
        ships (that's what the bearing line is for). Once genuinely in
        radar range, a contact behaves like any normal EE contact -
        clickable, targetable, all the usual radar interactions work.

    PASSIVE SONAR (separate toggle button):
      - Unchanged from before: if an unfriendly ship within
        PASSIVE_DETECT_RANGE fires an active ping, you get a bearing-only
        alert about the PINGER's direction (not the ships it revealed).

    KNOWN LIMITATION - read before relying on this:
      radar_trace.icon is a property of the ship itself, not of a
      specific viewer. That means there's no way to make your own ship
      look permanently solid on your own crew's screens while still
      correctly fading on an enemy's screen when THEY ping you - it's
      the same global icon either way. This script does not attempt to
      work around that; your own ship will visually flash/fade the same
      as anyone else's when pinged. Doing this properly (per-observer
      visibility) needs an engine change, not a script change.

    USAGE:
    1. Drop this file in scripts/sonar_system.lua
    2. In your scenario, near the top: require("sonar_system")
    3. After creating each submarine (with your own radar range already
       set in its template):
           enableSonarSystem(myShip)
       Don't call setRadarTrace() on these ships yourself afterward -
       this script owns the icon from here on.

       If a ship's own icon flashing/fading when IT is pinged feels
       disorienting for its crew (e.g. their own player ship), opt it
       out of icon changes entirely with a second argument:
           enableSonarSystem(myShip, true)
       Everything else still works normally for an exempt ship - it can
       still ping and be pinged, still shows up in bearing alerts, still
       makes other ships' icons fade as normal. Only ITS OWN icon is
       left exactly as the ship template set it, forever.
    4. In your scenario's update(delta) function, call: updateSonar(delta)

    Also see the chat notes on the Science ("Sonar") screen: call
    template:setCanScan(false) on your ship templates to remove the
    Scan button/functionality (this is a built-in EE function, nothing
    to add here) - and drop the updated locale file in to rename the
    "Other" tab to "Sonar". The "Scanning" tab itself can't be removed
    from the tab bar without an engine change, but with scanning
    disabled it's functionally empty.
]]--

-- ==== Tunable settings ====

-- How far an active sonar ping reaches for bearing-only detection.
local ACTIVE_SONAR_RANGE = 20000

-- Seconds between pings while Active Sonar is toggled on.
local SONAR_PING_INTERVAL = 12

-- How long each active-contact bearing line stays on screen.
local ACTIVE_ALERT_DURATION = 8

-- Max simultaneous active-contact bearing lines shown at once.
local MAX_ACTIVE_CONTACTS = 6

-- Seconds for a pinged ship's icon to fade from opaque back to invisible.
-- Only visible for contacts also within your (short) radar range.
local SONAR_FADE_DURATION = 6.0

-- How far away a ship with Passive Sonar can pick up someone else's ping.
local PASSIVE_DETECT_RANGE = 9000

-- How long a passive contact alert stays on screen before clearing.
local PASSIVE_ALERT_DURATION = 8

-- Sound file played on ping. Test whether your players actually hear
-- this (server-vs-client audio reach) before relying on it.
local SONAR_SOUND = "sfx/customFrontier/sonar-ping.wav"
local PASSIVE_SONAR_SOUND = "sfx/customFrontier/passive-ping.wav"
-- Which crew station(s) get the sonar toggle buttons / alerts.
local SONAR_STATIONS = {"Science"}

-- Icon frames from fully opaque (0) to fully invisible (5). Ship with
-- the script (resources/radar/sonar_ping_0.png ... _5.png).
local ICON_FRAMES = {
    "sonar_ping_0.png", -- fully opaque
    "sonar_ping_1.png",
    "sonar_ping_2.png",
    "sonar_ping_3.png",
    "sonar_ping_4.png",
    "sonar_ping_5.png", -- fully invisible
}
local ICON_STEPS = #ICON_FRAMES - 1 -- 5


-- ==== Internal state - no need to touch below this line ====

local sonarShips = {}

function enableSonarSystem(ship, iconExempt)
    ship.sonar_active = false
    ship.passive_active = true
    ship.sonar_timer = SONAR_PING_INTERVAL
    ship.reveal_timer = 0        -- seconds left of "revealed by a ping" icon flash
    ship.current_icon_index = ICON_STEPS
    ship.passive_alert_timer = 0
    ship.active_contacts = {}    -- list of {bearing=, timer=}
    ship.sonar_icon_exempt = iconExempt or false

    if not ship.sonar_icon_exempt then
        ship:setRadarTrace(ICON_FRAMES[ICON_STEPS + 1]) -- start fully invisible
    end
    -- Exempt ships are left exactly as their template set them, and stay
    -- that way forever - this script will never call setRadarTrace on them.

    table.insert(sonarShips, ship)
    refreshSonarButtons(ship)
end

function refreshSonarButtons(ship)
    for _, station in ipairs(SONAR_STATIONS) do
        ship:addCustomButton(station, "sonar_active_toggle",
            ship.sonar_active and "Active Sonar: ON" or "Active Sonar: OFF",
            function()
                ship.sonar_active = not ship.sonar_active
                if ship.sonar_active then
                    ship.sonar_timer = 0.1
                end
                refreshSonarButtons(ship)
            end)

        ship:addCustomButton(station, "sonar_passive_toggle",
            ship.passive_active and "Passive Sonar: ON" or "Passive Sonar: OFF",
            function()
                ship.passive_active = not ship.passive_active
                refreshSonarButtons(ship)
            end,10)
    end
end

local function bearingBetween(fromShip, toShip)
    local fx, fy = fromShip:getPosition()
    local tx, ty = toShip:getPosition()
    local angle = math.atan(ty - fy, tx - fx) * 180 / math.pi + 90
    angle = angle % 360
    return math.floor(angle + 0.5)
end

local function distanceBetween(a, b)
    local ax, ay = a:getPosition()
    local bx, by = b:getPosition()
    return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2)
end

local function refreshActiveContactDisplay(ship)
    for i = 1, MAX_ACTIVE_CONTACTS do
        local c = ship.active_contacts[i]
        for _, station in ipairs(SONAR_STATIONS) do
            if c then
                ship:addCustomInfo(station, "active_contact_" .. i,
                    "Active sonar contact: bearing " .. c.bearing, 20)
            else
                ship:removeCustom("active_contact_" .. i)
            end
        end
    end
end

local function pingSonar(ship)
	if ship.playSonarSound then
    playSoundFile(SONAR_SOUND)
	end
    local contacts = {}
    for _, other in ipairs(sonarShips) do
        if other ~= ship and other:isValid() and ship:isValid() then
            local distance = distanceBetween(ship, other)

            if distance <= ACTIVE_SONAR_RANGE then
                table.insert(contacts, {
                    bearing = bearingBetween(ship, other),
                    timer = ACTIVE_ALERT_DURATION,
                })
                -- Flash+fade the target's own icon - only visually
                -- meaningful if it's also within actual radar range.
                -- Skipped entirely for icon-exempt ships.
                if not other.sonar_icon_exempt then
                    other.reveal_timer = SONAR_FADE_DURATION
                end
            end

            -- Passive detection: anyone listening nearby notices the
            -- ping itself and gets a bearing to the PINGER.
            if other.passive_active and not other:isFriendly(ship)
                and distance <= PASSIVE_DETECT_RANGE then
                local bearing = bearingBetween(other, ship)
                other.passive_alert_timer = PASSIVE_ALERT_DURATION
				if other.playSonarSound then
					playSoundFile(PASSIVE_SONAR_SOUND)
				end
                for _, station in ipairs(SONAR_STATIONS) do
                    other:addCustomInfo(station, "passive_contact",
                        "Passive contact: bearing " .. bearing, 30)
                end
            end
        end
    end

    ship.active_contacts = contacts
    refreshActiveContactDisplay(ship)
end

local function updateIcon(ship)
    if ship.sonar_icon_exempt then
        return -- never touch this ship's icon
    end

    local index
    if ship.reveal_timer > 0 then
        local t = 1 - (ship.reveal_timer / SONAR_FADE_DURATION)
        index = math.floor(t * ICON_STEPS + 0.5)
        index = math.max(0, math.min(ICON_STEPS, index))
    else
        index = ICON_STEPS
    end

    if index ~= ship.current_icon_index then
        ship.current_icon_index = index
        ship:setRadarTrace(ICON_FRAMES[index + 1])
    end
end

function updateSonar(delta)
    -- Active ping timers.
    for _, ship in ipairs(sonarShips) do
        if ship:isValid() and ship.sonar_active then
            ship.sonar_timer = ship.sonar_timer - delta
            if ship.sonar_timer <= 0 then
                ship.sonar_timer = SONAR_PING_INTERVAL
                pingSonar(ship)
            end
        end
    end

    for _, ship in ipairs(sonarShips) do
        if ship:isValid() then
            -- Decay active-contact bearing lines, drop expired ones.
            local kept = {}
            local changed = false
            for _, c in ipairs(ship.active_contacts) do
                c.timer = c.timer - delta
                if c.timer > 0 then
                    table.insert(kept, c)
                else
                    changed = true
                end
            end
            ship.active_contacts = kept
            if changed then
                refreshActiveContactDisplay(ship)
            end

            -- Decay the radar-trace flash/fade timer and update the icon.
            if ship.reveal_timer > 0 then
                ship.reveal_timer = math.max(0, ship.reveal_timer - delta)
            end
            updateIcon(ship)

            -- Decay the passive-contact alert.
            if ship.passive_alert_timer > 0 then
                ship.passive_alert_timer = ship.passive_alert_timer - delta
                if ship.passive_alert_timer <= 0 then
                    for _, station in ipairs(SONAR_STATIONS) do
                        ship:removeCustom("passive_contact")
                    end
                end
            end
        end
    end
end
