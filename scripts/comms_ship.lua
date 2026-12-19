--- Default comms script of every `CpuShip`. A friendly ship accepts orders.
--
-- @script comms_ship

local MISSILE_TYPES = {"Homing", "Mine", "Decoy"}

local commsShipMainMenu, commsShipFriendly, commsShipEnemy, commsShipNeutral, getStatusReport, formatWaypoint

--- Main menu of communication.
--
-- Uses one of `commsShipFriendly`, `commsShipNeutral`, `commsShipEnemy`.
--
-- @tparam PlayerSpaceship comms_source
-- @tparam CpuShip comms_target
function commsShipMainMenu(comms_source, comms_target)
    if comms_target.comms_data == nil then
        comms_target.comms_data = {friendlyness = random(0.0, 100.0)}
    end

    if comms_source:isFriendly(comms_target) then
        return commsShipFriendly(comms_source, comms_target)
    end
    if comms_source:isEnemy(comms_target) and comms_target:isFriendOrFoeIdentifiedBy(comms_source) then
        return commsShipEnemy(comms_source, comms_target)
    end
    return commsShipNeutral(comms_target)
end

--- Handle friendly communication.
--
-- @tparam PlayerSpaceship comms_source
-- @tparam CpuShip comms_target
function commsShipFriendly(comms_source, comms_target)
    local comms_data = comms_target.comms_data
    if comms_data.friendlyness < 20 then
        setCommsMessage(_("shipAssist-comms", "What do you want?"))
    else
        setCommsMessage(_("shipAssist-comms", "Sir, how can we assist?"))
    end
    addCommsReply(
        _("shipAssist-comms", "Defend a waypoint"),
        function()
            if comms_source:getWaypointCount() == 0 then
                setCommsMessage(_("shipAssist-comms", "No waypoints set. Please set a waypoint first."))
                addCommsReply(_("Back"), commsShipMainMenu)
            else
                setCommsMessage(_("shipAssist-comms", "Which waypoint should we defend?"))
                for n = 1, comms_source:getWaypointCount() do
                    addCommsReply(
                        string.format(_("shipAssist-comms", "Defend %s"), formatWaypoint(n)),
                        function()
                            local x, y = comms_source:getWaypoint(n)
                            comms_target:orderDefendLocation(x, y)
                            setCommsMessage(string.format(
                                _("shipAssist-comms", "We are heading to assist at %s."), formatWaypoint(n)))
                            addCommsReply(_("Back"), commsShipMainMenu)
                        end
                    )
                end
            end
        end
    )
    if comms_data.friendlyness > 0.2 then
        addCommsReply(
            _("shipAssist-comms", "Assist me"),
            function()
                setCommsMessage(_("shipAssist-comms", "Heading toward you to assist."))
                comms_target:orderDefendTarget(comms_source)
                addCommsReply(_("Back"), commsShipMainMenu)
            end
        )
    end
    addCommsReply(
        _("shipAssist-comms", "Report status"),
        function()
            setCommsMessage(getStatusReport(comms_target))
            addCommsReply(_("Back"), commsShipMainMenu)
        end
    )
    local nearby_objects = comms_target:getObjectsInRange(5000)
    for index = 1, #nearby_objects do
        local obj = nearby_objects[index]
        if obj.typeName == "SpaceStation" and not comms_target:isEnemy(obj) then
            addCommsReply(
                string.format(_("shipAssist-comms", "Dock at %s"), obj:getCallSign()),
                function()
                    setCommsMessage(string.format(_("shipAssist-comms", "Docking at %s."), obj:getCallSign()))
                    comms_target:orderDock(obj)
                    addCommsReply(_("Back"), commsShipMainMenu)
                end
            )
        end
    end
    return true
end

--- Handle enemy communication.
--
-- @tparam PlayerSpaceship comms_source
-- @tparam CpuShip comms_target
function commsShipEnemy(comms_source, comms_target)
    local comms_data = comms_target.comms_data
    if comms_data.friendlyness > 50 then
        setCommsMessage(_("shipEnemy-comms", "Mind your own business!"))

        comms_data.friendlyness = comms_data.friendlyness - random(0, 10)
        addCommsReply(
            _("shipEnemy-comms", "We will see to your destruction!"),
            function()
                if random(0, 100) < 30 then
                    comms_target:orderAttack(comms_source)
                    setCommsMessage(_("shipEnemy-comms", "You will not leave these waters!"))
                else
                    setCommsMessage(_("shipEnemy-comms", "Your feeble threats are meaningless."))
                end
            end
        )
        return true
    end
    return false
end

--- Handle neutral communication.
--
-- @tparam CpuShip comms_target
function commsShipNeutral(comms_target)
    local message
    if comms_target.comms_data.friendlyness > 50 then
        message = _("ship-comms", [[Sorry, we have no time to chat with you.

We are on an important mission.]])
    else
        message = _("ship-comms", [[We have nothing for you.

Good day.]])
    end
    setCommsMessage(message)
    return true
end

--- Return status report of ship: its hull and missiles.
--
-- @tparam ShipTemplateBasedObject ship
-- @treturn string
function getStatusReport(ship)
    local hull_percent = math.floor(ship:getHull() / ship:getHullMax() * 100)
    local msg = string.format(_("shipAssist-comms", "Hull: %d%%\n"), hull_percent)

    for index = 1, #MISSILE_TYPES do
        local missile_type = MISSILE_TYPES[index]
        local stored_max = math.floor(ship:getWeaponStorageMax(missile_type))
        if stored_max > 0 then
            local stored = math.floor(ship:getWeaponStorage(missile_type))
            msg = msg .. string.format(_("shipAssist-comms", "%s: %d/%d\n"), missile_type, stored, stored_max)
        end
    end

    return msg
end

--- Format integer i as "WP i".
--
-- @tparam integer i the index of the waypoint
-- @treturn string "WP i"
function formatWaypoint(i)
    return string.format(_("shipAssist-comms", "WP %d"), i)
end

-- `comms_source` and `comms_target` are global in comms script.
commsShipMainMenu(comms_source, comms_target)
