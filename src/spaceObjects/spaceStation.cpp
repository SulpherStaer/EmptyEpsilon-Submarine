#include "spaceObjects/explosionEffect.h"
#include "spaceObjects/spaceStation.h"
#include "spaceObjects/spaceship.h"
#include "spaceObjects/playerSpaceship.h"
#include "shipTemplate.h"
#include "playerInfo.h"
#include "factionInfo.h"
#include "mesh.h"
#include "main.h"
#include "pathPlanner.h"
#include "cpuShip.h"

#include "scriptInterface.h"

/// A SpaceStation is an immobile human structure: a base, a wreck, a container, a pipeline.
/// Its template (scripts/shiptemplates/customFrontier_Structures.lua) decides what it is:
/// - With a hull of 0 it is scenery that nothing can destroy. Otherwise damage destroys it.
/// - Its default callsign is the template's name and a number.
/// Nothing can dock with it, and it doesn't answer when hailed.
/// Example: SpaceStation():setTemplate("Base"):setPosition(5000, 2000):setRotation(90)
REGISTER_SCRIPT_SUBCLASS(SpaceStation, ShipTemplateBasedObject)
{
}

REGISTER_MULTIPLAYER_CLASS(SpaceStation, "SpaceStation");
SpaceStation::SpaceStation()
: ShipTemplateBasedObject(300, "SpaceStation")
{
    restocks_scan_probes = false;
    restocks_missiles_docked = false;
    comms_script_name = "";
    setRadarSignatureInfo(0.2, 0.5, 0.5);

    callsign = "DS" + string(getMultiplayerId());
}

void SpaceStation::drawOnRadar(sp::RenderTarget& renderer, glm::vec2 position, float scale, float rotation, bool long_range)
{
    float sprite_scale = scale * getRadius() * 1.5f / 32;

    if (!long_range)
    {
        sprite_scale *= 0.7f;
        drawShieldsOnRadar(renderer, position, scale, rotation, sprite_scale, true);
    }
    sprite_scale = std::max(0.15f, sprite_scale);
    glm::u8vec4 color{255,255,255,255};
    if (factionInfo[getFactionId()])
        color = factionInfo[getFactionId()]->getGMColor();
    if (my_spaceship)
    {
        if (isEnemy(my_spaceship))
            color = glm::u8vec4(255, 0, 0, 255);
        else if (isFriendly(my_spaceship))
            color = glm::u8vec4(128, 255, 128, 255);
        else
            color = glm::u8vec4(128, 128, 255, 255);
    }
    float size = my_spaceship ? sprite_scale * 32 : contactPixels(getRadius(), scale) * 2.0f;
    renderer.drawRotatedSprite(radar_trace, position, size, getRotation() - rotation, color);
}

// Flat things on the floor, far below the depth the subs are at: subs and torpedoes pass over them.
static bool liesOnFloor(const string& template_name)
{
    return template_name == "Pipeline" || template_name == "Wreck";
}

void SpaceStation::update(float delta)
{
    ShipTemplateBasedObject::update(delta);
    if (liesOnFloor(template_name))
        setCollisionPhysics(false, true);
}

void SpaceStation::applyTemplateValues()
{
    can_be_destroyed = ship_template->hull > 0.0f;
    callsign = ship_template->getLocaleName() + " " + string(getMultiplayerId());
    if (liesOnFloor(template_name))
        return;     // nothing to steer around
    PathPlannerManager::getInstance()->addAvoidObject(this, getRadius() * 1.5f);
}

void SpaceStation::destroyedByDamage(DamageInfo& info)
{
    ExplosionEffect* e = new ExplosionEffect();
    e->setSize(getRadius());
    e->setPosition(getPosition());
    e->setRadarSignatureInfo(0.0, 0.4, 0.4);

    if (info.instigator)
    {
        float points = 0;
        if (shield_count > 0)
        {
            for(int n=0; n<shield_count; n++)
            {
                points += shield_max[n] * 0.1f;
            }
            points /= shield_count;
        }
        points += hull_max * 0.1f;
        if (isEnemy(info.instigator))
            info.instigator->addReputationPoints(points);
        else
            info.instigator->removeReputationPoints(points);
    }
}

// The AI picks any enemy it can target, and a creature would bite a base forever.
bool SpaceStation::canBeTargetedBy(P<SpaceObject> other)
{
    return !liesOnFloor(template_name) && !P<CpuShip>(other);
}

string SpaceStation::getExportLine()
{
    string ret = "SpaceStation()";
    ret += ":setTemplate(\"" + template_name + "\")";

    if (getShortRangeRadarRange() != ship_template->short_range_radar_range)
    {
        ret += ":setShortRangeRadarRange(" + string(getShortRangeRadarRange(), 0) + ")";
    }

    if (getLongRangeRadarRange() != ship_template->long_range_radar_range)
    {
        ret += ":setLongRangeRadarRange(" + string(getLongRangeRadarRange(), 0) + ")";
    }

    ret += ":setFaction(\"" + getFaction() + "\")";
    ret += ":setCallSign(\"" + getCallSign() + "\")";
    ret += ":setPosition(" + string(getPosition().x, 0) + ", " + string(getPosition().y, 0) + ")";
    ret += ":setRotation(" + string(getRotation(), 0) + ")";

    return ret;
}
