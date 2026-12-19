#include "shipTemplateBasedObject.h"
#include "multiplayer_server.h"
#include "passiveSonar.h"
#include "sonarContact.h"

#include "scriptInterface.h"

#include "tween.h"
#include "i18n.h"

/// A ShipTemplateBasedObject (STBO) is an object class created from a ShipTemplate.
/// This is the parent class of SpaceShip (CpuShip, PlayerSpaceship) and SpaceStation objects, which inherit all STBO functions and can be created by scripts.
/// Objects of this class can't be created by scripts, but SpaceStation and child classes of SpaceShip can.
REGISTER_SCRIPT_SUBCLASS_NO_CREATE(ShipTemplateBasedObject, SpaceObject)
{
    /// Sets the ShipTemplate that defines this STBO's traits, and then applies them to this STBO.
    /// ShipTemplates define the STBO's class, weapons, hull strength, 3D appearance, and more.
    /// See the ShipTemplate class for details, and files in scripts/shiptemplates/ for the default templates.
    /// An invalid ShipTemplate name has no effect and logs an error.
    /// ShipTemplate string names are case-sensitive.
    /// Examples:
    /// CpuShip():setTemplate("Test Sub")
    /// PlayerSpaceship():setTemplate("Test Sub")
    /// SpaceStation():setTemplate("Base")
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setTemplate);
    /// Sets this STBO's vessel classification name, such as "Starfighter" or "Cruiser".
    /// This overrides the vessel class name provided by the ShipTemplate.
    /// Example: stbo:setTypeName("Prototype")
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setTypeName);
    /// Returns this STBO's vessel classification name.
    /// Example:
    /// stbo:setTypeName("Prototype")
    /// stbo:getTypeName() -- returns "Prototype"
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, getTypeName);
    /// Returns this STBO's hull points.
    /// Example: stbo:getHull()
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, getHull);
    /// Returns this STBO's maximum limit of hull points.
    /// Example: stbo:getHullMax()
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, getHullMax);
    /// Sets this STBO's hull points.
    /// If set to a value larger than the maximum, this sets the value to the limit.
    /// A negative value has no effect.
    /// Note that setting this value to 0 doesn't immediately destroy the STBO.
    /// Example: stbo:setHull(100) -- sets the hull points to 100, or to the maximum if that is less than 100
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setHull);
    /// Sets this STBO's maximum limit of hull points, and lowers the hull points to it if needed.
    /// A negative value has no effect.
    /// Note that SpaceStations can't repair their own hull, so this only changes the percentage of remaining hull.
    /// Example: stbo:setHullMax(100) -- sets the hull point limit to 100
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setHullMax);
    /// Defines whether this STBO can be destroyed by damage.
    /// Defaults to true.
    /// Example: stbo:setCanBeDestroyed(false) -- prevents the STBO from being destroyed by damage
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setCanBeDestroyed);
    /// Returns whether the STBO can be destroyed by damage.
    /// Example: stbo:getCanBeDestroyed()
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, getCanBeDestroyed);
    /// Sets this STBO's trace image.
    /// Valid values are filenames of PNG images relative to the resources/radar directory.
    /// Radar trace images should be white with a transparent background.
    /// Example: stbo:setRadarTrace("sub.png") -- sets the radar trace to resources/radar/sub.png
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setRadarTrace);
    /// Sets this STBO's impulse engine sound effect.
    /// Valid values are filenames of WAV files relative to the resources/ directory.
    /// Use a looping sound file that tolerates being pitched up and down as the ship's impulse speed changes.
    /// Example: stbo:setImpulseSoundFile("sfx/engine.wav") -- sets the impulse sound to resources/sfx/engine.wav
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setImpulseSoundFile);
    /// Returns whether this STBO supplies energy to docked PlayerSpaceships.
    /// Example: stbo:getSharesEnergyWithDocked()
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, getSharesEnergyWithDocked);
    /// Defines whether this STBO supplies energy to docked PlayerSpaceships.
    /// Example: stbo:setSharesEnergyWithDocked(false)
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setSharesEnergyWithDocked);
    /// Returns whether this STBO repairs docked SpaceShips.
    /// Example: stbo:getRepairDocked()
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, getRepairDocked);
    /// Defines whether this STBO repairs docked SpaceShips.
    /// Example: stbo:setRepairDocked(true)
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setRepairDocked);
    /// Returns whether the STBO restocks scan probes for docked PlayerSpaceships.
    /// Example: stbo:getRestocksScanProbes()
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, getRestocksScanProbes);
    /// Defines whether the STBO restocks scan probes for docked PlayerSpaceships.
    /// Example: stbo:setRestocksScanProbes(true)
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setRestocksScanProbes);
    /// Returns whether this STBO restocks missiles for docked CpuShips.
    /// Example: stbo:getRestocksMissilesDocked()
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, getRestocksMissilesDocked);
    /// Defines whether this STBO restocks missiles for docked CpuShips.
    /// To restock docked PlayerSpaceships' weapons, use a comms script. See ShipTemplateBasedObject:setCommsScript() and :setCommsFunction().
    /// Example: stbo:setRestocksMissilesDocked(true)
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setRestocksMissilesDocked);
    /// Returns this STBO's long-range radar range.
    /// Example: stbo:getLongRangeRadarRange()
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, getLongRangeRadarRange);
    /// Sets this STBO's long-range radar range.
    /// PlayerSpaceships use this range on the science and operations screens' radar.
    /// AI orders of CpuShips use this range to detect potential targets.
    /// Example: stbo:setLongRangeRadarRange(20000) -- sets the long-range radar range to 20U
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setLongRangeRadarRange);
    /// Returns this STBO's short-range radar range.
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, getShortRangeRadarRange);
    /// Sets this STBO's short-range radar range.
    /// PlayerSpaceships use this range on the helms, weapons, tactical and single pilot screens' radar,
    /// and for the area that friendly ships and stations share on the relay screen.
    /// AI orders of CpuShips use this range to decide when to disengage pursuit of fleeing targets.
    /// Example: stbo:setShortRangeRadarRange(4000) -- sets the short-range radar range to 4U
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, setShortRangeRadarRange);
    /// Defines a function to call when this STBO takes damage.
    /// Passes the object taking damage and the instigator SpaceObject (or nil) to the function.
    /// Example: stbo:onTakingDamage(function(this_stbo,instigator) print(this_stbo:getCallSign() .. " was damaged by " .. instigator:getCallSign()) end)
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, onTakingDamage);
    /// Defines a function to call when this STBO is destroyed by taking damage.
    /// Passes the destroyed object and the instigator SpaceObject, or nil when there is none, to the function.
    /// Example: stbo:onDestruction(function(stbo,instigator) print(stbo:getCallSign() .. " was destroyed") end)
    REGISTER_SCRIPT_CLASS_FUNCTION(ShipTemplateBasedObject, onDestruction);
}

ShipTemplateBasedObject::ShipTemplateBasedObject(float collision_range, string multiplayer_name, float multiplayer_significant_range)
: SpaceObject(collision_range, multiplayer_name, multiplayer_significant_range)
{
    setCollisionPhysics(true, true);

    hull_strength = hull_max = 100.0;

    long_range_radar_range = 30000.0f;
    short_range_radar_range = 5000.0f;

    registerMemberReplication(&template_name);
    registerMemberReplication(&type_name);
    registerMemberReplication(&radar_trace);
    registerMemberReplication(&impulse_sound_file);
    registerMemberReplication(&hull_strength, 0.5);
    registerMemberReplication(&hull_max);
    registerMemberReplication(&long_range_radar_range, 0.5);
    registerMemberReplication(&short_range_radar_range, 0.5);

    callsign = "[" + string(getMultiplayerId()) + "]";

    can_be_destroyed = true;
    registerMemberReplication(&can_be_destroyed);
    registerMemberReplication(&bang_range);
}

void ShipTemplateBasedObject::makeBang(float range)
{
    if (!game_server || range < bang_range)     // a louder one still rings
        return;
    bang_range = range;
    bang_time = 6.0f;   // longer than Sonar's listen_interval, so it can't miss one
}

float ShipTemplateBasedObject::getNoiseSpeed()
{
    return isCreature(this) ? SpaceObject::getNoiseSpeed() : 0.0f;      // a sub's propeller makes no sound
}

void ShipTemplateBasedObject::update(float delta)
{
    if (game_server)
    {
        bang_time = std::max(bang_time - delta, 0.0f);
        if (bang_time <= 0.0f)
            bang_range = 0.0f;
    }
    if (!ship_template || ship_template->getName() != template_name)
    {
        ship_template = ShipTemplate::getTemplate(template_name);

        if (!ship_template)
        {
            LOG(ERROR) << "ShipTemplateBasedObject with ID " << string(getMultiplayerId()) << " lacked a template, so it was destroyed.";
            destroy();
            return;
        }

        ship_template->setCollisionData(this);
        model_info.setData(ship_template->model_data);
    }
}

std::unordered_map<string, string> ShipTemplateBasedObject::getGMInfo()
{
    std::unordered_map<string, string> ret;
    ret[trMark("gm_info", "CallSign")] = callsign;
    ret[trMark("gm_info", "Type")] = type_name;
    ret[trMark("gm_info", "Hull")] = string(hull_strength) + "/" + string(hull_max);
    return ret;
}

void ShipTemplateBasedObject::takeDamage(float damage_amount, DamageInfo info)
{
    if (damage_amount > 0.0f)
    {
        makeBang(passive_bang);     // an explosion that did it is louder (ExplosionEffect)
        takeHullDamage(damage_amount, info);
    }

    if (hull_strength > 0)
    {
        if (on_taking_damage.isSet())
        {
            if (info.instigator)
            {
                on_taking_damage.call<void>(P<ShipTemplateBasedObject>(this), P<SpaceObject>(info.instigator));
            } else {
                on_taking_damage.call<void>(P<ShipTemplateBasedObject>(this));
            }
        }
    }
}

void ShipTemplateBasedObject::takeHullDamage(float damage_amount, DamageInfo& info)
{
    hull_strength -= damage_amount;
    if (hull_strength <= 0.0f && !can_be_destroyed)
    {
        hull_strength = 1;
    }
    if (hull_strength <= 0.0f)
    {
        destroyedByDamage(info);
        if (on_destruction.isSet())
        {
            if (info.instigator)
            {
                on_destruction.call<void>(P<ShipTemplateBasedObject>(this), P<SpaceObject>(info.instigator));
            } else {
                on_destruction.call<void>(P<ShipTemplateBasedObject>(this));
            }
        }
        destroy();
    }
}

void ShipTemplateBasedObject::setTemplate(string template_name)
{
    P<ShipTemplate> new_ship_template = ShipTemplate::getTemplate(template_name);
    if (!new_ship_template) return;
    this->template_name = template_name;
    ship_template = new_ship_template;
    type_name = template_name;

    hull_strength = hull_max = ship_template->hull;

    long_range_radar_range = ship_template->long_range_radar_range;
    short_range_radar_range = ship_template->short_range_radar_range;

    radar_trace = ship_template->radar_trace;
    impulse_sound_file = ship_template->impulse_sound_file;

    shares_energy_with_docked = ship_template->shares_energy_with_docked;
    repair_docked = ship_template->repair_docked;

    ship_template->setCollisionData(this);
    model_info.setData(ship_template->model_data);

    applyTemplateValues();
}

void ShipTemplateBasedObject::onTakingDamage(ScriptSimpleCallback callback)
{
    this->on_taking_damage = callback;
}

void ShipTemplateBasedObject::onDestruction(ScriptSimpleCallback callback)
{
    this->on_destruction = callback;
}

