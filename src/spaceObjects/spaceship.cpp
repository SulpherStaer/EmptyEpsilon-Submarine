#include "spaceship.h"

#include <array>

#include <i18n.h>

#include "mesh.h"
#include "random.h"
#include "shipTemplate.h"
#include "playerInfo.h"
#include "factionInfo.h"
#include "spaceObjects/explosionEffect.h"
#include "particleEffect.h"
#include "textureManager.h"
#include "multiplayer_client.h"
#include "gameGlobalInfo.h"
#include "seabed.h"
#include "sonarContact.h"

#include "scriptInterface.h"

#include <SDL_assert.h>

/// A SpaceShip is a ShipTemplateBasedObject controlled by either the AI (CpuShip) or players (PlayerSpaceship).
/// It can carry and deploy weapons, dock with or carry docked ships, and move using impulse, jump, or warp drives.
/// It's also subject to being moved by collision physics, unlike SpaceStations, which remain stationary.
/// This is the parent class of CpuShip and PlayerSpaceship objects, which inherit all STBO and SpaceShip functions.
/// Objects of this class can't be created by scripts, but its child classes can.
REGISTER_SCRIPT_SUBCLASS_NO_CREATE(SpaceShip, ShipTemplateBasedObject)
{
    /// [DEPRECATED]
    /// Use SpaceShip:isFriendOrFoeIdentifiedBy() or SpaceShip:isFriendOrFoeIdentifiedByFaction().
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isFriendOrFoeIdentified);
    /// [DEPRECATED]
    /// Use SpaceShip:isFullyScannedBy() or SpaceShip:isFullyScannedByFaction().
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isFullyScanned);
    /// Returns whether this SpaceShip has been identified by the given ship as either hostile or friendly.
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isFriendOrFoeIdentifiedBy);
    /// Returns whether this SpaceShip has been fully scanned by the given ship.
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isFullyScannedBy);
    /// Returns whether this SpaceShip has been identified by the given faction as either hostile or friendly.
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isFriendOrFoeIdentifiedByFaction);
    /// Returns whether this SpaceShip has been fully scanned by the given faction.
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isFullyScannedByFaction);
    /// Returns whether this SpaceShip is docked with a station or another ship.
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isDocked);
    /// Returns the object with which this SpaceShip is docked.
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getDockedWith);
    /// Returns whether this SpaceShip has been identified by the given SpaceObject as either hostile or friendly.
    /// Example: ship:isFriendOrFoeIdentifiedBy(enemy)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isFriendOrFoeIdentifiedBy);
    /// Returns whether this SpaceShip has been fully scanned by the given SpaceObject.
    /// See also SpaceObject:isScannedBy().
    /// Example: ship:isFullyScannedBy(enemy)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isFullyScannedBy);
    /// Returns whether this SpaceShip has been identified by the given faction as either hostile or friendly.
    /// Example: ship:isFriendOrFoeIdentifiedByFaction("Kraylor")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isFriendOrFoeIdentifiedByFaction);
    /// Returns whether this SpaceShip has been fully scanned by the given faction.
    /// See also SpaceObject:isScannedByFaction().
    /// Example: ship:isFullyScannedByFaction("Kraylor")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isFullyScannedByFaction);
    /// Returns whether this SpaceShip is docked with the given SpaceObject.
    /// Example: ship:isDocked(base) -- returns true if `ship` is fully docked with `base`
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, isDocked);
    /// Returns the SoaceObject with which this SpaceShip is docked.
    /// Example: base = ship:getDockedWith()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getDockedWith);
    /// Returns the EDockingState value of this SpaceShip.
    /// 0 = Not docked
    /// 1 = Docking in progress
    /// 2 = Docked
    /// Example: ds = ship:getDockingState()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getDockingState);
    /// Returns this SpaceShip's weapons target.
    /// For a CpuShip, this can differ from its orders target.
    /// Example: target = ship:getTarget()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getTarget);
    /// Returns the number of the given weapon type stocked by this SpaceShip.
    /// Example: homing = ship:getWeaponStorage("Homing")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getWeaponStorage);
    /// Returns this SpaceShip's capacity for the given weapon type.
    /// Example: homing_max = ship:getWeaponStorageMax("Homing")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getWeaponStorageMax);
    /// Sets the number of the given weapon type stocked by this SpaceShip.
    /// Example: ship:setWeaponStorage("Homing", 2) -- this ship has 2 Homing missiles
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setWeaponStorage);
    /// Sets this SpaceShip's capacity for the given weapon type.
    /// If this ship has more stock of that weapon type than the new capacity, its stock is reduced.
    /// However, if this ship's capacity for a weapon type is increased, its stocks are not.
    /// Use SpaceShip:setWeaponStorage() to update the stocks.
    /// Example: ship:setWeaponStorageMax("Homing", 4) -- this ship can carry 4 Homing missiles
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setWeaponStorageMax);
    /// Returns this SpaceShip's energy capacity.
    /// Example: ship:getMaxEnergy()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getMaxEnergy);
    /// Sets this SpaceShip's energy capacity.
    /// CpuShips don't consume energy. Setting this value has no effect on their behavior or functionality.
    /// For PlayerSpaceships, see PlayerSpaceship:setEnergyLevelMax().
    /// Example: ship:setMaxEnergy(800)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setMaxEnergy);
    /// Returns this SpaceShip's energy level.
    /// Example: ship:getEnergy()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getEnergy);
    /// Sets this SpaceShip's energy level.
    /// Valid values are any greater than 0 and less than the energy capacity (getMaxEnergy()).
    /// Invalid values are ignored.
    /// CpuShips don't consume energy. Setting this value has no effect on their behavior or functionality.
    /// For PlayerSpaceships, see PlayerSpaceship:setEnergyLevel().
    /// Example: ship:setEnergy(1000) -- sets the ship's energy to 1000 if its capacity is 1000 or more
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setEnergy);
    /// Returns whether this SpaceShip has the given system.
    /// Example: ship:hasSystem("impulse") -- returns true if the ship has impulse drive
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, hasSystem);
    /// Returns the given system's health on this SpaceShip.
    /// Returns a value between 0.0 (fully disabled) and 1.0 (undamaged).
    /// Example: ship:getSystemHealth("impulse")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSystemHealth);
    /// Sets the given system's health on this SpaceShip.
    /// Valid range is 0.0 (fully disabled) and 1.0 (undamaged).
    /// Example: ship:setSystemHealth("impulse",0.5) -- sets the ship's impulse drive to half damaged
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setSystemHealth);
    /// Returns the given system's maximum health on this SpaceShip.
    /// Returns a value between 0.0 (fully disabled) and 1.0 (undamaged).
    /// Example: ship:getSystemHealthMax("impulse")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSystemHealthMax);
    /// Sets the given system's maximum health on this SpaceShip.
    /// Valid range is 0.0 (fully disabled) and 1.0 (undamaged).
    /// Example: ship:setSystemHealthMax("impulse", 0.5) -- limits the ship's impulse drive health to half
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setSystemHealthMax);
    /// Returns the given system's heat level on this SpaceShip.
    /// Returns a value between 0.0 (no heat) and 1.0 (overheating).
    /// Example: ship:getSystemHeat("impulse")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSystemHeat);
    /// Sets the given system's heat level on this SpaceShip.
    /// CpuShips don't generate or manage heat. Setting this has no effect on them.
    /// Valid range is 0.0 (fully disabled) to 1.0 (undamaged).
    /// Example: ship:setSystemHeat("impulse", 0.5) -- sets the ship's impulse drive heat to half of capacity
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setSystemHeat);
    /// Returns the given system's rate of heating or cooling, in percent (0.01 = 1%) per second?, on this SpaceShip.
    /// Example: ship:getSystemHeatRate("impulse")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSystemHeatRate);
    /// Sets the given system's rate of heating or cooling, in percent (0.01 = 1%) per second?, on this SpaceShip.
    /// CpuShips don't generate or manage heat. Setting this has no effect on them.
    /// Example: ship:setSystemHeatRate("impulse", 0.05)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setSystemHeatRate);
    /// Returns the given system's power level on this SpaceShip.
    /// Returns a value between 0.0 (unpowered) and 1.0 (fully powered).
    /// Example: ship:getSystemPower("impulse")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSystemPower);
    /// Sets the given system's power level.
    /// Valid range is 0.0 (unpowered) to 1.0 (fully powered).
    /// Example: ship:setSystemPower("impulse", 0.5) -- sets the ship's impulse drive to half power
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setSystemPower);
    /// Returns the given system's rate of consuming power, in points per second?, in this SpaceShip.
    /// Example: ship:getSystemPowerRate("impulse")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSystemPowerRate);
    /// Sets the given system's rate of consuming power, in points per second?, in this SpaceShip.
    /// CpuShips don't consume energy. Setting this has no effect.
    /// Example: ship:setSystemPowerRate("impulse", 0.4)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setSystemPowerRate);
    /// Returns the relative power drain factor for the given system.
    /// Example: ship:getSystemPowerFactor("impulse")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSystemPowerFactor);
    /// Sets the relative power drain factor? for the given system in this SpaceShip.
    /// "reactor" has a negative value because it generates power rather than draining it.
    /// CpuShips don't consume energy. Setting this has no effect.
    /// Example: ship:setSystemPowerFactor("impulse", 4)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setSystemPowerFactor);
    /// Returns the coolant distribution for the given system in this SpaceShip.
    /// Returns a value between 0.0 (none) and 1.0 (capacity).
    /// Example: ship:getSystemCoolant("impulse")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSystemCoolant);
    /// Sets the coolant quantity for the given system in this SpaceShip.
    /// CpuShips don't generate or manage heat. Setting this has no effect on them.
    /// Valid range is 0.0 (none) to 1.0 (capacity).
    /// Example: ship:setSystemPowerFactor("impulse", 4)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setSystemCoolant);
    /// Returns the rate at which the given system in this SpaceShip takes coolant, in points per second?
    /// Example: ship:getSystemCoolantRate("impulse")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSystemCoolantRate);
    /// Sets the rate at which the given system in this SpaceShip takes coolant, in points per second?
    /// CpuShips don't generate or manage heat. Setting this has no effect on them.
    /// Example: ship:setSystemCoolantRate("impulse", 1.2)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setSystemCoolantRate);
    /// Returns this SpaceShip's forward and reverse impulse speed limits.
    /// Examples:
    /// forward,reverse = getImpulseMaxSpeed()
    /// forward = getImpulseMaxSpeed() -- forward speed only
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getImpulseMaxSpeed);
    /// Sets this SpaceShip's maximum forward and reverse impulse speeds.
    /// The reverse maximum speed value is optional.
    /// Calling this with a single argument sets both forward and reverse maximum speeds to the same value.
    /// Examples:
    /// ship:setImpulseMaxSpeed(30,20) -- sets the max forward speed to 30 and reverse to 20
    /// ship:setImpulseMaxSpeed(30) -- sets the max forward and reverse speed to 30
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setImpulseMaxSpeed);
    /// Returns this SpaceShip's maximum rotational speed, in degrees per second?
    /// Example: ship:getRotationMaxSpeed()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getRotationMaxSpeed);
    /// Sets this SpaceShip's maximum rotational speed, in degrees per second?
    /// Example: ship:setRotationMaxSpeed(10)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setRotationMaxSpeed);
    /// Returns the SpaceShip's forward and reverse impulse acceleration values, in (unit?)
    /// Examples:
    /// forward,reverse = getAcceleration()
    /// forward = getAcceleration() -- forward acceleration only
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getAcceleration);
    /// Sets the SpaceShip's forward and reverse impulse acceleration values, in (unit?)
    /// The reverse acceleration value is optional.
    /// Calling with a single argument sets both forward and reverse acceleration to the same value.
    /// Examples:
    /// ship:setAcceleration(5,3.5) -- sets the max forward acceleration to 5 and reverse to 3.5
    /// ship:setAcceleration(5) -- sets the max forward and reverse acceleration to 5
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setAcceleration);
    /// Sets the SpaceShip's combat maneuvering capacities.
    /// The boost value sets the forward maneuver capacity, and the strafe value sets the lateral maneuver capacity.
    /// Example: ship:setCombatManeuver(400,250) -- sets boost capacity to 400 and lateral to 250
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setCombatManeuver);
    /// Sends out an active sonar ping. The ship's crew sees a ping ring expand on every sonar display.
    /// Example: ship:sonarPing()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, sonarPing);
    /// Returns how many sonar pings this ship has sent. Poll it to react to pings from the Sonar station.
    /// Example: if ship:getSonarPingCount() ~= last_count then ... end
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSonarPingCount);
    /// Sets how far this ship's active sonar reaches, in world units. The Sonar station sets it too (Short / Medium / Long). Defaults to 6000 (6U).
    /// The next ping uses it; scopes keep the last ping's range until then.
    /// Example: ship:setSonarRange(15000)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setSonarRange);
    /// Returns how far this ship's active sonar reaches, in world units.
    /// Example: range = ship:getSonarRange()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getSonarRange);
    /// Sets the number of WeaponTubes for this SpaceShip.
    /// Weapon tubes are 0-indexed. For example, 3 tubes would be indexed 0, 1, and 2.
    /// Ships are limited to a maximum of 16 weapon tubes.
    /// Example: ship:setWeaponTubeCount(4)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setWeaponTubeCount);
    /// Returns the number of WeaponTube on this SpaceShip.
    /// Example: ship:getWeaponTubeCount()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getWeaponTubeCount);
    /// Returns the weapon type loaded into the WeaponTube with the given index on this SpaceShip.
    /// Returns no value if no weapon is loaded, which includes the tube being in a loading or unloading state.
    /// Example: ship:getWeaponTubeLoadType(0)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getWeaponTubeLoadType);
    /// Sets which weapon types the WeaponTube with the given index on this SpaceShip can load.
    /// Note the spelling of "missle".
    /// Example: ship:weaponTubeAllowMissle(0,"Homing") -- allows Homing missiles to be loaded in WeaponTube 0
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, weaponTubeAllowMissle);
    /// Sets which weapon types the WeaponTube with the given index can't load on this SpaceShip.
    /// Note the spelling of "missle".
    /// Example: ship:weaponTubeDisallowMissle(0,"Homing") -- prevents Homing missiles from being loaded in tube 0
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, weaponTubeDisallowMissle);
    /// Sets a weapon tube with the given index on this SpaceShip to allow loading only the given weapon type.
    /// Example: ship:setWeaponTubeExclusiveFor(0,"Homing") -- allows only Homing missiles to be loaded in tube 0
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setWeaponTubeExclusiveFor);
    /// Sets the angle, relative to this SpaceShip's forward bearing, toward which the WeaponTube with the given index on this SpaceShip points.
    /// Accepts 0, negative, and positive values.
    /// Example:
    /// -- Sets tube 0 to point 90 degrees right of forward, and tube 1 to point 90 degrees left of forward
    /// ship:setWeaponTubeDirection(0,90):setWeaponTubeDirection(1,-90)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setWeaponTubeDirection);
    /// Sets the weapon size launched from the WeaponTube with the given index on this SpaceShip.
    /// Example: ship:setTubeSize(0,"large") -- sets tube 0 to fire large weapons
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setTubeSize);
    /// Returns the size of the weapon tube with the given index on this SpaceShip.
    /// Example: ship:getTubeSize(0)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getTubeSize);
    /// Returns the delay, in seconds, for loading and unloading the WeaponTube with the given index on this SpaceShip.
    /// Example: ship:getTubeLoadTime(0)
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getTubeLoadTime);
    /// Sets the time, in seconds, required to load the weapon tube with the given index on this SpaceShip.
    /// Example: ship:setTubeLoadTime(0,12) -- sets the loading time for tube 0 to 12 seconds
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setTubeLoadTime);
    /// Sets the radar trace image for this SpaceShip.
    /// Valid values are filenames to PNG images relative to the resources/radar/ directory.
    /// Radar trace images should be white with a transparent background.
    /// Only scanned SpaceShips use a specific radar trace image. Unscanned SpaceShips always display as an arrow.
    /// Example: ship:setRadarTrace("blip.png") -- displays a dot for this ship on radar when scanned
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setRadarTrace);
    /// Returns the dynamic gravitational radar signature value emitted by this SpaceShip.
    /// Ship functions can dynamically modify this SpaceShip's radar signature values.
    /// Example: ship:getDynamicRadarSignatureGravity()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getDynamicRadarSignatureGravity);
    /// Returns the dynamic electrical radar signature value emitted by this SpaceShip.
    /// Ship functions can dynamically modify this SpaceShip's radar signature values.
    /// Example: ship:getDynamicRadarSignatureElectrical()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getDynamicRadarSignatureElectrical);
    /// Returns the dynamic biological radar signature value emitted by this SpaceShip.
    /// Ship functions can dynamically modify this SpaceShip's radar signature values.
    /// Example: ship:getDynamicRadarSignatureBiological()
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, getDynamicRadarSignatureBiological);
    /// Broadcasts a message from this SpaceShip to the comms of all other SpaceShips matching the threshold.
    /// The threshold value can be an integer equivalent of EFactionVsFactionState:
    /// 0: Broadcast to all friendly SpaceShips
    /// 1: Broadcast to all friendly and neutral SpaceShips
    /// 2: Broadcast to all SpaceShips, including enemies
    /// Providing an invalid threshold value defaults to broadcasting only to friendly SpaceShips.
    /// Examples:
    /// ship:addBroadcast(1, "Help!")
    /// ship:addBroadcast(2, "We're taking over!")
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, addBroadcast);
    /// Sets the scan state of this SpaceShip for every faction.
    /// Example: ship:setScanState("fullscan") -- every faction treats this ship as fully scanned
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setScanState);
    /// Sets the scan state of this SpaceShip for a given faction.
    /// Example: ship:setScanStateByFaction("Kraylor","fullscan") -- Kraylor faction treats this ship as fully scanned
    REGISTER_SCRIPT_CLASS_FUNCTION(SpaceShip, setScanStateByFaction);
}

std::array<float, SYS_COUNT> SpaceShip::default_system_power_factors{
    /*SYS_Reactor*/     -25.f,
    /*SYS_BeamWeapons*/   3.f,
    /*SYS_MissileSystem*/ 1.f,
    /*SYS_Maneuver*/      2.f,
    /*SYS_Impulse*/       4.f,
    /*SYS_Warp*/          5.f,
    /*SYS_JumpDrive*/     5.f,
    /*SYS_FrontShield*/   5.f,
    /*SYS_RearShield*/    5.f,
    /*SYS_HullCharger*/   4.f,
};

SpaceShip::SpaceShip(string multiplayerClassName, float multiplayer_significant_range)
: ShipTemplateBasedObject(50, multiplayerClassName, multiplayer_significant_range)
{
    setCollisionPhysics(true, false);

    target_rotation = getRotation();
    impulse_request = 0.0f;
    current_impulse = 0;
    weapon_tube_count = 0;
    turn_speed = 10.f;
    impulse_max_speed = 600.f;
    impulse_max_reverse_speed = 600.f;
    combat_maneuver_charge = 1.f;
    combat_maneuver_boost_request = 0.f;
    combat_maneuver_boost_active = 0.f;
    combat_maneuver_strafe_request = 0.f;
    combat_maneuver_strafe_active = 0.f;
    combat_maneuver_boost_speed = 0.0f;
    combat_maneuver_strafe_speed = 0.0f;
    target_id = -1;
    docking_state = DS_NotDocking;
    impulse_acceleration = 20.f;
    impulse_reverse_acceleration = 20.f;
    energy_level = 1000;
    max_energy_level = 1000;

    registerMemberReplication(&target_rotation, 1.5f);
    registerMemberReplication(&impulse_request, 0.1f);
    registerMemberReplication(&current_impulse, 0.5f);
    registerMemberReplication(&weapon_tube_count);
    registerMemberReplication(&target_id);
    registerMemberReplication(&turn_speed);
    registerMemberReplication(&impulse_max_speed);
    registerMemberReplication(&impulse_max_reverse_speed);
    registerMemberReplication(&impulse_acceleration);
    registerMemberReplication(&impulse_reverse_acceleration);
    registerMemberReplication(&docking_state);
    registerMemberReplication(&docked_style);
    registerMemberReplication(&combat_maneuver_charge, 0.5f);
    registerMemberReplication(&combat_maneuver_boost_request);
    registerMemberReplication(&combat_maneuver_boost_active, 0.2f);
    registerMemberReplication(&combat_maneuver_strafe_request);
    registerMemberReplication(&combat_maneuver_strafe_active, 0.2f);
    registerMemberReplication(&combat_maneuver_boost_speed);
    registerMemberReplication(&combat_maneuver_strafe_speed);
    registerMemberReplication(&radar_trace);

    for(unsigned int n=0; n<SYS_COUNT; n++)
    {
        SDL_assert(n < default_system_power_factors.size());
        systems[n].health = 1.0f;
        systems[n].health_max = 1.0f;
        systems[n].power_level = 1.0f;
        systems[n].power_rate_per_second = ShipSystem::default_power_rate_per_second;
        systems[n].power_request = 1.0f;
        systems[n].coolant_level = 0.0f;
        systems[n].coolant_rate_per_second = ShipSystem::default_coolant_rate_per_second;
        systems[n].coolant_request = 0.0f;
        systems[n].heat_level = 0.0f;
        systems[n].heat_rate_per_second = ShipSystem::default_heat_rate_per_second;
        systems[n].power_factor = default_system_power_factors[n];

        registerMemberReplication(&systems[n].health, 0.1f);
        registerMemberReplication(&systems[n].health_max, 0.1f);
    }

    for(int n = 0; n < max_weapon_tubes; n++)
    {
        weapon_tube[n].setParent(this);
        weapon_tube[n].setIndex(n);
    }

    for(int n = 0; n < MW_Count; n++)
    {
        weapon_storage[n] = 0;
        weapon_storage_max[n] = 0;
        registerMemberReplication(&weapon_storage[n]);
        registerMemberReplication(&weapon_storage_max[n]);
    }

    sonar_ping_count = 0;
    sonar_range = 6000.0f;
    sonar_ping_range = sonar_range;
    registerMemberReplication(&sonar_ping_count);
    registerMemberReplication(&sonar_range);
    registerMemberReplication(&sonar_ping_range);

    scanning_complexity_value = -1;
    scanning_depth_value = -1;

    // Ships can have dynamic signatures. Initialize a default baseline value
    // from which clients derive the dynamic signature on update.
    setRadarSignatureInfo(0.05f, 0.2f, 0.2f);

    if (game_server)
        setCallSign(gameGlobalInfo->getNextShipCallsign());
}

//due to a suspected compiler bug this deconstructor needs to be explicitly defined
SpaceShip::~SpaceShip()
{
}

void SpaceShip::applyTemplateValues()
{
    weapon_tube_count = ship_template->weapon_tube_count;
    energy_level = max_energy_level = ship_template->energy_storage_amount;

    impulse_max_speed = ship_template->impulse_speed;
    impulse_max_reverse_speed = ship_template->impulse_reverse_speed;
    impulse_acceleration = ship_template->impulse_acceleration;
    impulse_reverse_acceleration = ship_template->impulse_reverse_acceleration;
    
    turn_speed = ship_template->turn_speed;
    combat_maneuver_boost_speed = ship_template->combat_maneuver_boost_speed;
    combat_maneuver_strafe_speed = ship_template->combat_maneuver_strafe_speed;
    for(int n=0; n<max_weapon_tubes; n++)
    {
        weapon_tube[n].setLoadTimeConfig(ship_template->weapon_tube[n].load_time);
        weapon_tube[n].setDirection(ship_template->weapon_tube[n].direction);
        weapon_tube[n].setSize(ship_template->weapon_tube[n].size);
        for(int m=0; m<MW_Count; m++)
        {
            if (ship_template->weapon_tube[n].type_allowed_mask & (1 << m))
                weapon_tube[n].allowLoadOf(EMissileWeapons(m));
            else
                weapon_tube[n].disallowLoadOf(EMissileWeapons(m));
        }
    }
    for(int n=0; n<MW_Count; n++)
        weapon_storage[n] = weapon_storage_max[n] = ship_template->weapon_storage[n];

    ship_template->setCollisionData(this);
    model_info.setData(ship_template->model_data);
}

void SpaceShip::draw3D()
{
    if (docked_style == DockStyle::Internal) return;
    ShipTemplateBasedObject::draw3D();
}

RawRadarSignatureInfo SpaceShip::getDynamicRadarSignatureInfo()
{
    // Adjust radar_signature dynamically based on current state and activity.
    // radar_signature becomes the ship's baseline radar signature.
    RawRadarSignatureInfo signature_delta;

    // For each ship system ...
    for(int n = 0; n < SYS_COUNT; n++)
    {
        ESystem ship_system = static_cast<ESystem>(n);

        // ... increase the biological band based on system heat, offset by
        // coolant.
        signature_delta.biological += std::max(
            0.0f,
            std::min(
                1.0f,
                getSystemHeat(ship_system) - (getSystemCoolant(ship_system) / 10.0f)
            )
        );

        // ... adjust the electrical band if system power allocation is not
        // 100%.
        if (getSystemPower(ship_system) != 1.0f)
        {
            // Underpowered systems reduce the total electrical signal output.
            signature_delta.electrical += std::max(
                -1.0f,
                std::min(
                    1.0f,
                    getSystemPower(ship_system) - 1.0f
                )
            );
        }
    }

    // Update the signature by adding the delta to its baseline.
    RawRadarSignatureInfo info = getRadarSignatureInfo();
    info += signature_delta;
    return info;
}

void SpaceShip::drawOnRadar(sp::RenderTarget& renderer, glm::vec2 position, float scale, float rotation, bool long_range)
{
    if (docked_style == DockStyle::Internal) return;

    // Set up the radar sprite for objects.
    string object_sprite = radar_trace;
    // If the object is a ship that hasn't been scanned, draw the default icon.
    // Otherwise, draw the ship-specific icon.
    if (my_spaceship && (getScannedStateFor(my_spaceship) == SS_NotScanned || getScannedStateFor(my_spaceship) == SS_FriendOrFoeIdentified))
    {
        object_sprite = "radar/ship.png";
    }

    glm::u8vec4 color;
    if (my_spaceship == this)
    {
        color = glm::u8vec4(192, 192, 255, 255);
    }else if (my_spaceship)
    {
        if (getScannedStateFor(my_spaceship) != SS_NotScanned)
        {
            if (isEnemy(my_spaceship))
                color = glm::u8vec4(255, 0, 0, 255);
            else if (isFriendly(my_spaceship))
                color = glm::u8vec4(128, 255, 128, 255);
            else
                color = glm::u8vec4(128, 128, 255, 255);
        }else{
            color = glm::u8vec4(192, 192, 192, 255);
        }
    }else{
        if (factionInfo[getFactionId()])
            color = factionInfo[getFactionId()]->getGMColor();
    }
    float size = long_range ? 22.0f : 32.0f;
    if (!my_spaceship)
        size = contactPixels(getRadius(), scale) * 2.0f;    // the GM sees it as large as the players do
    renderer.drawRotatedSprite(object_sprite, position, size, contactHeading(this) - rotation, color);
}

void SpaceShip::drawOnGMRadar(sp::RenderTarget& renderer, glm::vec2 position, float scale, float rotation, bool long_range)
{
    if (docked_style == DockStyle::Internal) return;

    if (!long_range)
    {
        renderer.fillRect(sp::Rect(position.x - 30, position.y - 30, 60 * hull_strength / hull_max, 5), glm::u8vec4(128, 255, 128, 128));
    }
}

bool SpaceShip::isWallAhead(glm::vec2 velocity, float delta)
{
    float speed = glm::length(velocity);
    if (!gameGlobalInfo || delta <= 0.0f || speed < 0.1f)
        return false;
    glm::vec2 ahead = getPosition() + velocity / speed * std::max(getRadius(), speed * delta);
    float rock = seabedHeight(gameGlobalInfo->seabed_seed, gameGlobalInfo->seabed_features, ahead, false);
    return rock >= seabed_listener_height
        && rock > seabedHeight(gameGlobalInfo->seabed_seed, gameGlobalInfo->seabed_features, getPosition(), false);
}

void SpaceShip::update(float delta)
{
    ShipTemplateBasedObject::update(delta);

    if (hasCollisionShape() != (docked_style != DockStyle::Internal))
    {
        if (docked_style == DockStyle::Internal)
            setCollisionRadius(0);
        else if (ship_template)
            ship_template->setCollisionData(this);
        filtered_template = "";
    }
    updateCollisionFilter();

    if (game_server)
    {
        if (docking_state == DS_Docking)
        {
            if (!docking_target)
                docking_state = DS_NotDocking;
            else
                target_rotation = vec2ToAngle(getPosition() - docking_target->getPosition());
            if (fabs(angleDifference(target_rotation, getRotation())) < 10.0f)
                setImpulseRequest(-1.f);
            else
                setImpulseRequest(0.f);
        }
        if (docking_state == DS_Docked)
        {
            if (!docking_target)
            {
                docking_state = DS_NotDocking;
                docked_style = DockStyle::None;
            }else{
                setPosition(docking_target->getPosition() + rotateVec2(docking_offset, docking_target->getRotation()));
                target_rotation = vec2ToAngle(getPosition() - docking_target->getPosition());

                P<ShipTemplateBasedObject> docked_with_template_based = docking_target;
                if (docked_with_template_based && docked_with_template_based->repair_docked)  //Check if what we are docked to allows hull repairs, and if so, do it.
                {
                    if (hull_strength < hull_max)
                    {
                        hull_strength += delta;
                        if (hull_strength > hull_max)
                            hull_strength = hull_max;
                    }
                }
            }
            setImpulseRequest(0.f);
        }
    }

    float rotationDiff = angleDifference(getRotation(), target_rotation);

    if (rotationDiff > 1.0f)
        setAngularVelocity(turn_speed * getSystemEffectiveness(SYS_Maneuver));
    else if (rotationDiff < -1.0f)
        setAngularVelocity(-turn_speed * getSystemEffectiveness(SYS_Maneuver));
    else
        setAngularVelocity(rotationDiff * turn_speed * getSystemEffectiveness(SYS_Maneuver));

    //Here we want to have max speed at 100% impulse, and max reverse speed at -100% impulse
    float cap_speed = impulse_max_speed;
    
    if(current_impulse < 0 && impulse_max_reverse_speed <= 0.01f)
    {
        current_impulse = 0; //we could get stuck with a ship with no reverse speed, not being able to accelerate
    }
    if(current_impulse < 0) 
    {
        cap_speed = impulse_max_reverse_speed;
    }

    // Validate impulse request; this might not be necessary.
    setImpulseRequest(impulse_request);

    if (current_impulse < impulse_request)
    {
        if (cap_speed > 0)
            current_impulse += delta * (impulse_acceleration / cap_speed);
        if (current_impulse > impulse_request)
            current_impulse = impulse_request;
    }else if (current_impulse > impulse_request)
    {
        if (cap_speed > 0)
            current_impulse -= delta * (impulse_reverse_acceleration / cap_speed);
        if (current_impulse < impulse_request)
            current_impulse = impulse_request;
    }

    // Determine forward direction and velocity.
    auto forward = vec2FromAngle(getRotation());
    setVelocity(forward * (current_impulse * cap_speed * getSystemEffectiveness(SYS_Impulse)));

    if (combat_maneuver_boost_active > combat_maneuver_boost_request)
    {
        combat_maneuver_boost_active -= delta;
        if (combat_maneuver_boost_active < combat_maneuver_boost_request)
            combat_maneuver_boost_active = combat_maneuver_boost_request;
    }
    if (combat_maneuver_boost_active < combat_maneuver_boost_request)
    {
        combat_maneuver_boost_active += delta;
        if (combat_maneuver_boost_active > combat_maneuver_boost_request)
            combat_maneuver_boost_active = combat_maneuver_boost_request;
    }
    if (combat_maneuver_strafe_active > combat_maneuver_strafe_request)
    {
        combat_maneuver_strafe_active -= delta;
        if (combat_maneuver_strafe_active < combat_maneuver_strafe_request)
            combat_maneuver_strafe_active = combat_maneuver_strafe_request;
    }
    if (combat_maneuver_strafe_active < combat_maneuver_strafe_request)
    {
        combat_maneuver_strafe_active += delta;
        if (combat_maneuver_strafe_active > combat_maneuver_strafe_request)
            combat_maneuver_strafe_active = combat_maneuver_strafe_request;
    }

    // If the ship doesn't have thrusters in a given direction, don't try to fire them.
    if (combat_maneuver_boost_speed == 0)
    {
        combat_maneuver_boost_active = 0.0;
        combat_maneuver_boost_request = 0.0;
    }

    if (combat_maneuver_strafe_speed == 0)
    {
        combat_maneuver_strafe_active = 0.0;
        combat_maneuver_strafe_request = 0.0;
    }

    // If the ship is making a combat maneuver ...
    if (combat_maneuver_boost_active != 0.0f || combat_maneuver_strafe_active != 0.0f)
    {
        // ... consume its combat maneuver boost.
        combat_maneuver_charge -= fabs(combat_maneuver_boost_active) * delta / combat_maneuver_boost_max_time;
        combat_maneuver_charge -= fabs(combat_maneuver_strafe_active) * delta / combat_maneuver_strafe_max_time;

        // Use boost only if we have boost available.
        if (combat_maneuver_charge <= 0.0f)
        {
            combat_maneuver_charge = 0.0f;
            combat_maneuver_boost_request = 0.0f;
            combat_maneuver_strafe_request = 0.0f;
        }else
        {
            setVelocity(getVelocity() + forward * combat_maneuver_boost_speed * combat_maneuver_boost_active);
            setVelocity(getVelocity() + vec2FromAngle(getRotation() + 90) * combat_maneuver_strafe_speed * combat_maneuver_strafe_active);

            // Add heat to systems consuming combat maneuver boost.
            addHeat(SYS_Impulse, fabs(combat_maneuver_boost_active) * delta * heat_per_combat_maneuver_boost);
            addHeat(SYS_Maneuver, fabs(combat_maneuver_strafe_active) * delta * heat_per_combat_maneuver_strafe);
        }
    // If the ship isn't making a combat maneuver, recharge its boost.
    }else if (combat_maneuver_charge < 1.0f)
    {
        combat_maneuver_charge += (delta / combat_maneuver_charge_time) * (getSystemEffectiveness(SYS_Maneuver) + getSystemEffectiveness(SYS_Impulse)) / 2.0f;
        if (combat_maneuver_charge > 1.0f)
            combat_maneuver_charge = 1.0f;
    }

    for(int n=0; n<max_weapon_tubes; n++)
    {
        weapon_tube[n].update(delta);
    }

    for(int n=0; n<SYS_COUNT; n++)
    {
        systems[n].health = std::min(systems[n].health,systems[n].health_max);
    }

    model_info.engine_scale = std::min(1.0f, (float) std::max(fabs(getAngularVelocity() / turn_speed), fabs(current_impulse)));
}

P<SpaceObject> SpaceShip::getTarget()
{
    if (game_server)
        return game_server->getObjectById(target_id);
    return game_client->getObjectById(target_id);
}

DockStyle SpaceShip::canBeDockedBy(P<SpaceObject> obj)
{
    if (isEnemy(obj) || !ship_template)
        return DockStyle::None;
    P<SpaceShip> ship = obj;
    if (!ship || !ship->ship_template)
        return DockStyle::None;
    if (ship_template->external_dock_classes.count(ship->ship_template->getClass()) > 0)
        return DockStyle::External;
    if (ship_template->external_dock_classes.count(ship->ship_template->getSubClass()) > 0)
        return DockStyle::External;
    if (ship_template->internal_dock_classes.count(ship->ship_template->getClass()) > 0)
        return DockStyle::Internal;
    if (ship_template->internal_dock_classes.count(ship->ship_template->getSubClass()) > 0)
        return DockStyle::Internal;
    return DockStyle::None;
}

static constexpr uint16_t vehicle_bit = 0x0002;     // Box2D collision category of everything that isn't a creature

// A player sub is about to drive into this ship, or pushes on after a hit. One that is already over or under it stays there.
bool SpaceShip::isBeingRammed()
{
    const float reach = 100.0f;
    const float touching = 5.0f;
    const bool solid = (filtered_mask & vehicle_bit) != 0;
    for(int index = 0; index < GameGlobalInfo::max_player_ships; index++)
    {
        P<PlayerSpaceship> sub = gameGlobalInfo->getPlayerShip(index);
        if (!sub)
            continue;
        float gap = getGapTo(sub);
        if (gap < reach && (gap > 0.0f || solid) && sub->isRamming(this))
            return true;
        if (gap < touching && solid && sub->getRamSpeed(this) > 0.0f)
            return true;
    }
    return false;
}

void SpaceShip::updateCollisionFilter()
{
    const uint16_t other_bit = 0x0001;      // Box2D's default, what everything but a vehicle has
    const uint16_t all_bits = 0xFFFF;
    P<FactionInfo> faction = factionInfo[getFactionId()];
    bool creature = isCreature(this);
    bool passing = creature && !(faction && faction->getName() == "Hostile")    // HOSTILE_FACTION in scripts/creatures.lua
        && !isBeingRammed();
    const uint16_t category = creature ? other_bit : vehicle_bit;
    const uint16_t mask = passing ? uint16_t(all_bits & ~vehicle_bit) : all_bits;
    if (filtered_template == template_name && filtered_category == category && filtered_mask == mask)
        return;
    filtered_template = template_name;
    filtered_category = category;
    filtered_mask = mask;
    setCollisionFilter(category, mask);
}

void SpaceShip::collide(Collisionable* other, float force)
{
    if (docking_state == DS_Docking && fabs(angleDifference(target_rotation, getRotation())) < 10.0f)
    {
        P<SpaceObject> dock_object = P<Collisionable>(other);
        if (dock_object == docking_target)
        {
            docking_state = DS_Docked;
            docked_style = docking_target->canBeDockedBy(this);
            docking_offset = rotateVec2(getPosition() - other->getPosition(), -other->getRotation());
            float length = glm::length(docking_offset);
            docking_offset = docking_offset / length * (length + 2.0f);
        }
    }
}

void SpaceShip::requestDock(P<SpaceObject> target)
{
    if (!target
        || target == this
        || docking_state != DS_NotDocking
        || target->canBeDockedBy(this) == DockStyle::None)
        return;

    if (glm::length(getPosition() - target->getPosition()) > 1000 + target->getRadius())
        return;

    docking_state = DS_Docking;
    docking_target = target;
}

void SpaceShip::requestUndock()
{
    if (docking_state == DS_Docked && getSystemEffectiveness(SYS_Impulse) > 0.1f)
    {
        docked_style = DockStyle::None;
        docking_state = DS_NotDocking;
        setImpulseRequest(0.5f);
    }
}

void SpaceShip::abortDock()
{
    if (docking_state == DS_Docking)
    {
        docking_state = DS_NotDocking;
        setImpulseRequest(0.f);
        target_rotation = getRotation();
    }
}

int SpaceShip::scanningComplexity(P<SpaceObject> other)
{
    if (scanning_complexity_value > -1)
        return scanning_complexity_value;
    switch(gameGlobalInfo->scanning_complexity)
    {
    case SC_None:
        return 0;
    case SC_Simple:
        return 1;
    case SC_Normal:
        if (getScannedStateFor(other) == SS_SimpleScan)
            return 2;
        return 1;
    case SC_Advanced:
        if (getScannedStateFor(other) == SS_SimpleScan)
            return 3;
        return 2;
    }
    return 0;
}

int SpaceShip::scanningChannelDepth(P<SpaceObject> other)
{
    if (scanning_depth_value > -1)
        return scanning_depth_value;
    switch(gameGlobalInfo->scanning_complexity)
    {
    case SC_None:
        return 0;
    case SC_Simple:
        return 1;
    case SC_Normal:
        return 2;
    case SC_Advanced:
        return 2;
    }
    return 0;
}

void SpaceShip::scannedBy(P<SpaceObject> other)
{
    switch(getScannedStateFor(other))
    {
    case SS_NotScanned:
    case SS_FriendOrFoeIdentified:
        setScannedStateFor(other, SS_SimpleScan);
        break;
    case SS_SimpleScan:
        setScannedStateFor(other, SS_FullScan);
        break;
    case SS_FullScan:
        break;
    }
}

void SpaceShip::setScanState(EScannedState state)
{
    for(unsigned int faction_id = 0; faction_id < factionInfo.size(); faction_id++)
    {
        setScannedStateForFaction(faction_id, state);
    }
}

void SpaceShip::setScanStateByFaction(string faction_name, EScannedState state)
{
    setScannedStateForFaction(FactionInfo::findFactionId(faction_name), state);
}

bool SpaceShip::isFriendOrFoeIdentified()
{
    LOG(WARNING) << "Deprecated \"isFriendOrFoeIdentified\" function called, use isFriendOrFoeIdentifiedBy or isFriendOrFoeIdentifiedByFaction.";
    for(unsigned int faction_id = 0; faction_id < factionInfo.size(); faction_id++)
    {
        if (getScannedStateForFaction(faction_id) > SS_NotScanned)
            return true;
    }
    return false;
}

bool SpaceShip::isFullyScanned()
{
    LOG(WARNING) << "Deprecated \"isFullyScanned\" function called, use isFullyScannedBy or isFullyScannedByFaction.";
    for(unsigned int faction_id = 0; faction_id < factionInfo.size(); faction_id++)
    {
        if (getScannedStateForFaction(faction_id) >= SS_FullScan)
            return true;
    }
    return false;
}

bool SpaceShip::isFriendOrFoeIdentifiedBy(P<SpaceObject> other)
{
    return getScannedStateFor(other) >= SS_FriendOrFoeIdentified;
}

bool SpaceShip::isFullyScannedBy(P<SpaceObject> other)
{
    return getScannedStateFor(other) >= SS_FullScan;
}

bool SpaceShip::isFriendOrFoeIdentifiedByFaction(int faction_id)
{
    return getScannedStateForFaction(faction_id) >= SS_FriendOrFoeIdentified;
}

bool SpaceShip::isFullyScannedByFaction(int faction_id)
{
    return getScannedStateForFaction(faction_id) >= SS_FullScan;
}

void SpaceShip::didAnOffensiveAction()
{
    //We did an offensive action towards our target.
    // Check for each faction. If this faction knows if the target is an enemy or a friendly, it now knows if this object is an enemy or a friendly.
    for(unsigned int faction_id=0; faction_id<factionInfo.size(); faction_id++)
    {
        if (getScannedStateForFaction(faction_id) == SS_NotScanned)
        {
            if (getTarget() && getTarget()->getScannedStateForFaction(faction_id) != SS_NotScanned)
                setScannedStateForFaction(faction_id, SS_FriendOrFoeIdentified);
        }
    }
}

void SpaceShip::takeHullDamage(float damage_amount, DamageInfo& info)
{
    if (gameGlobalInfo->use_system_damage)
    {
        ESystem random_system = ESystem(irandom(0, SYS_COUNT - 1));
        //Damage the system compared to the amount of hull damage you would do. If we have less hull strength you get more system damage.
        float system_damage = (damage_amount / hull_max) * 3.0f;
        if (info.type == DT_Energy)
            system_damage *= 2.5f;
        systems[random_system].health -= system_damage;
        if (systems[random_system].health < -1.0f)
            systems[random_system].health = -1.0f;
    }

    ShipTemplateBasedObject::takeHullDamage(damage_amount, info);
}

void SpaceShip::destroyedByDamage(DamageInfo& info)
{
    ExplosionEffect* e = new ExplosionEffect();
    e->setSize(getRadius() * 1.5f);
    e->setPosition(getPosition());
    e->setRadarSignatureInfo(0.f, 0.2f, 0.2f);

    if (info.instigator)
    {
        float points = hull_max * 0.1f;
        if (isEnemy(info.instigator))
            info.instigator->addReputationPoints(points);
        else
            info.instigator->removeReputationPoints(points);
    }
}

bool SpaceShip::hasSystem(ESystem system)
{
    switch(system)
    {
    case SYS_None:
    case SYS_Warp:
    case SYS_JumpDrive:
    case SYS_BeamWeapons:
    case SYS_FrontShield:
    case SYS_RearShield:
    case SYS_COUNT:
        return false;
    case SYS_MissileSystem:
        return weapon_tube_count > 0;
    case SYS_HullCharger:
        return has_hull_charger;
    case SYS_Reactor:
        return true;
    case SYS_Maneuver:
        return turn_speed > 0.0f;
    case SYS_Impulse:
        return impulse_max_speed > 0.0f;
    }
    return true;
}

float SpaceShip::getSystemEffectiveness(ESystem system)
{
    float power = systems[system].power_level;

    // Degrade all systems except the reactor once energy level drops below 10.
    if (system != SYS_Reactor)
    {
        if (energy_level < 10.0f && energy_level > 0.0f && power > 0.0f)
            power = std::min(power * energy_level / 10.0f, power);
        else if (energy_level <= 0.0f || power <= 0.0f)
            power = 0.0f;
    }

    // Degrade damaged systems.
    if (gameGlobalInfo && gameGlobalInfo->use_system_damage)
        return std::max(0.0f, power * systems[system].health);

    // If a system cannot be damaged, excessive heat degrades it.
    return std::max(0.0f, power * (1.0f - systems[system].heat_level));
}

void SpaceShip::setWeaponTubeCount(int amount)
{
    weapon_tube_count = std::max(0, std::min(amount, max_weapon_tubes));
    for(int n=weapon_tube_count; n<max_weapon_tubes; n++)
    {
        weapon_tube[n].forceUnload();
    }
}

int SpaceShip::getWeaponTubeCount()
{
    return weapon_tube_count;
}

EMissileWeapons SpaceShip::getWeaponTubeLoadType(int index)
{
    if (index < 0 || index >= weapon_tube_count)
        return MW_None;
    if (!weapon_tube[index].isLoaded())
        return MW_None;
    return weapon_tube[index].getLoadType();
}

void SpaceShip::weaponTubeAllowMissle(int index, EMissileWeapons type)
{
    if (index < 0 || index >= weapon_tube_count)
        return;
    weapon_tube[index].allowLoadOf(type);
}

void SpaceShip::weaponTubeDisallowMissle(int index, EMissileWeapons type)
{
    if (index < 0 || index >= weapon_tube_count)
        return;
    weapon_tube[index].disallowLoadOf(type);
}

void SpaceShip::setWeaponTubeExclusiveFor(int index, EMissileWeapons type)
{
    if (index < 0 || index >= weapon_tube_count)
        return;
    for(int n=0; n<MW_Count; n++)
        weapon_tube[index].disallowLoadOf(EMissileWeapons(n));
    weapon_tube[index].allowLoadOf(type);
}

void SpaceShip::setWeaponTubeDirection(int index, float direction)
{
    if (index < 0 || index >= weapon_tube_count)
        return;
    weapon_tube[index].setDirection(direction);
}

void SpaceShip::setTubeSize(int index, EMissileSizes size)
{
    if (index < 0 || index >= weapon_tube_count)
        return;
    weapon_tube[index].setSize(size);
}

EMissileSizes SpaceShip::getTubeSize(int index)
{
    if (index < 0 || index >= weapon_tube_count)
        return MS_Medium;
    return weapon_tube[index].getSize();
}

float SpaceShip::getTubeLoadTime(int index)
{
    if (index < 0 || index >= weapon_tube_count) {
        return 0;
    }
    return weapon_tube[index].getLoadTimeConfig();
}

void SpaceShip::setTubeLoadTime(int index, float time)
{
    if (index < 0 || index >= weapon_tube_count) {
        return;
    }
    weapon_tube[index].setLoadTimeConfig(time);
}

void SpaceShip::addBroadcast(int threshold, string message)
{
    if ((threshold < 0) || (threshold > 2))     //if an invalid threshold is defined, alert and default to ally only
    {
        LOG(ERROR) << "Invalid threshold: " << threshold;
        threshold = 0;
    }

    message = this->getCallSign() + " : " + message; //append the callsign at the start of broadcast

    glm::u8vec4 color = glm::u8vec4(255, 204, 51, 255); //default : yellow, should never be seen

    for(int n=0; n<GameGlobalInfo::max_player_ships; n++)
    {
        bool addtolog = 0;
        P<PlayerSpaceship> ship = gameGlobalInfo->getPlayerShip(n);
        if (ship)
        {
            if (this->isFriendly(ship))
            {
                color = glm::u8vec4(154, 255, 154, 255); //ally = light green
                addtolog = 1;
            }
            else if ((FactionInfo::getState(this->getFactionId(), ship->getFactionId()) == FVF_Neutral) && ((threshold >= FVF_Neutral)))
            {
                color = glm::u8vec4(128,128,128, 255); //neutral = grey
                addtolog = 1;
            }
            else if ((this->isEnemy(ship)) && (threshold == FVF_Enemy))
            {
                color = glm::u8vec4(255,102,102, 255); //enemy = light red
                addtolog = 1;
            }

            if (addtolog)
            {
                ship->addToShipLog(message, color);
            }
        }
    }
}

string SpaceShip::getScriptExportModificationsOnTemplate()
{
    // Exports attributes common to ships as Lua script function calls.
    // Initialize the exported string.
    string ret = "";

    // If traits don't differ from the ship template, don't bother exporting
    // them.
    if (getTypeName() != ship_template->getName())
        ret += ":setTypeName(\"" + getTypeName() + "\")";
    if (hull_max != ship_template->hull)
        ret += ":setHullMax(" + string(hull_max, 0) + ")";
    if (hull_strength != ship_template->hull)
        ret += ":setHull(" + string(hull_strength, 0) + ")";
    if (impulse_max_speed != ship_template->impulse_speed)
        ret += ":setImpulseMaxSpeed(" + string(impulse_max_speed, 1) + ")";
    if (impulse_max_reverse_speed != ship_template->impulse_reverse_speed)
        ret += ":setImpulseMaxReverseSpeed(" + string(impulse_max_reverse_speed, 1) + ")";
    if (turn_speed != ship_template->turn_speed)
        ret += ":setRotationMaxSpeed(" + string(turn_speed, 1) + ")";

    // Missile weapon data
    if (weapon_tube_count != ship_template->weapon_tube_count)
        ret += ":setWeaponTubeCount(" + string(weapon_tube_count) + ")";

    for(int n=0; n<weapon_tube_count; n++)
    {
        WeaponTube& tube = weapon_tube[n];
        auto& template_tube = ship_template->weapon_tube[n];
        if (tube.getDirection() != template_tube.direction)
        {
            ret += ":setWeaponTubeDirection(" + string(n) + ", " + string(tube.getDirection(), 0) + ")";
        }
        //TODO: Weapon tube "type_allowed_mask"
        //TODO: Weapon tube "load_time"
        if (tube.getSize() != template_tube.size)
        {
            ret += ":setTubeSize(" + string(n) + ",\"" + getMissileSizeString(tube.getSize()) + "\")";
        }
    }
    for(int n=0; n<MW_Count; n++)
    {
        if (weapon_storage_max[n] != ship_template->weapon_storage[n])
            ret += ":setWeaponStorageMax(\"" + getMissileWeaponName(EMissileWeapons(n)) + "\", " + string(weapon_storage_max[n]) + ")";
        if (weapon_storage[n] != ship_template->weapon_storage[n])
            ret += ":setWeaponStorage(\"" + getMissileWeaponName(EMissileWeapons(n)) + "\", " + string(weapon_storage[n]) + ")";
    }

    return ret;
}

string getMissileWeaponName(EMissileWeapons missile)
{
    switch(missile)
    {
    case MW_None:
        return "-";
    case MW_Homing:
        return "Homing";
    case MW_Nuke:
        return "Nuke";
    case MW_Mine:
        return "Mine";
    case MW_HVLI:
        return "HVLI";
    case MW_Decoy:
        return "Decoy";
    default:
        return "UNK: " + string(int(missile));
    }
}

string getLocaleMissileWeaponName(EMissileWeapons missile)
{
    switch(missile)
    {
    case MW_None:
        return "-";
    case MW_Homing:
        return tr("missile","Homing");
    case MW_Nuke:
        return tr("missile","Nuke");
    case MW_Mine:
        return tr("missile","Mine");
    case MW_HVLI:
        return tr("missile","HVLI");
    case MW_Decoy:
        return tr("missile","Decoy");
    default:
        return "UNK: " + string(int(missile));
    }
}

#include "spaceship.hpp"
