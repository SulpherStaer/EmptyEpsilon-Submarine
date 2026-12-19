#include <i18n.h>
#include "sonarContact.h"
#include <algorithm>
#include "main.h"
#include "gameGlobalInfo.h"
#include "passiveSonar.h"
#include "playerInfo.h"
#include "seabed.h"
#include "vectorUtils.h"
#include "spaceObjects/explosionEffect.h"
#include "spaceObjects/mine.h"
#include "spaceObjects/playerSpaceship.h"
#include "spaceObjects/scanProbe.h"
#include "spaceObjects/missiles/decoy.h"

static constexpr float arm_link_range = 2500.0f;    // the leash (ARM_LENGTH in scripts/creatures.lua) plus margin for an arm swinging back
static constexpr float sonar_clearance = 300.0f;    // rock this close to a contact's edge doesn't hide it

static bool hasTrace(P<SpaceObject> obj, const char* start)
{
    P<ShipTemplateBasedObject> ship = obj;
    return ship && ship->radar_trace.find(start) == 0;
}

bool isCreature(P<SpaceObject> obj)
{
    return hasTrace(obj, "radar/creature_");
}

bool isFishSchool(P<SpaceObject> obj)
{
    return hasTrace(obj, "radar/creature_fish");
}

bool isKrakenArm(P<SpaceObject> obj)
{
    return hasTrace(obj, "radar/creature_tentacle");
}

bool isKrakenBody(P<SpaceObject> obj)
{
    return hasTrace(obj, "radar/creature_kraken");
}

string sonarTrace(P<SpaceObject> obj)
{
    P<ShipTemplateBasedObject> ship = obj;
    return ship ? ship->radar_trace : string("");
}

// shortcut: nearest body heuristic, two krakens touching can cross-link; upgrade with a replicated owner id if that happens
P<SpaceObject> krakenBodyFor(P<SpaceObject> arm)
{
    P<SpaceObject> nearest;
    float nearest_distance = arm_link_range;
    foreach(SpaceObject, obj, space_object_list)
    {
        if (!isKrakenBody(obj))
            continue;
        float distance = glm::length(obj->getPosition() - arm->getPosition());
        if (distance < nearest_distance)
        {
            nearest = obj;
            nearest_distance = distance;
        }
    }
    return nearest;
}

P<SpaceObject> contactOwner(P<SpaceObject> obj)
{
    P<SpaceObject> body;
    if (isKrakenArm(obj))
        body = krakenBodyFor(obj);
    return body ? body : obj;
}

float contactHeading(P<SpaceObject> obj)
{
    P<SpaceObject> owner = contactOwner(obj);
    if (owner == obj || owner->getPosition() == obj->getPosition())
        return obj->getRotation();
    return vec2ToAngle(obj->getPosition() - owner->getPosition());
}

EContactClass trueContactClass(P<SpaceObject> obj)
{
    if (P<Decoy>(obj))
        return EContactClass::Vehicle;     // it has to fool the other side
    if (P<MissileWeapon>(obj))
        return EContactClass::Torpedo;
    if (P<Mine>(obj))
        return EContactClass::Mine;
    if (isCreature(obj))
        return EContactClass::Creature;
    if (P<SpaceShip>(obj) || P<ScanProbe>(obj))
        return EContactClass::Vehicle;
    if (P<ExplosionEffect>(obj))
        return EContactClass::Unknown;
    return EContactClass::Structure;
}

bool isHeard(P<SpaceObject> obj)
{
    const float distance = glm::length(obj->getPosition() - my_spaceship->getPosition());
    const float own_speed = glm::length(my_spaceship->getVelocity());
    return passiveHeard(obj->getNoiseSpeed(), distance, own_speed) || distance < passiveBangReach(obj->getBangRange(), own_speed);
}

std::vector<P<SpaceObject>> heardObjects()
{
    std::vector<P<SpaceObject>> heard;
    std::vector<P<SpaceObject>> explosions;
    foreach(SpaceObject, obj, space_object_list)
    {
        if (obj == my_spaceship || trueContactClass(obj) == EContactClass::Torpedo || isKrakenArm(obj) || !isHeard(obj))
            continue;
        (P<ExplosionEffect>(obj) ? explosions : heard).push_back(obj);
    }
    // An explosion against something that is heard itself is the same noise.
    const float same_place = 100.0f;
    const size_t hulls = heard.size();
    for(P<SpaceObject> explosion : explosions)
    {
        if (std::none_of(heard.begin(), heard.begin() + int(hulls), [&](P<SpaceObject> obj) { return obj->getGapTo(explosion) < same_place; }))
            heard.push_back(explosion);
    }
    return heard;
}

EContactClass contactClass(P<SpaceObject> obj)
{
    P<SpaceObject> contact = contactOwner(obj);
    if (!contact)
        return EContactClass::Unknown;
    EContactClass truth = trueContactClass(contact);
    if (truth == EContactClass::Torpedo || !my_spaceship)
        return truth;
    if (truth != EContactClass::Creature && my_spaceship->isFriendly(contact))
        return truth;
    return my_spaceship->getSonarLabel(contact->getMultiplayerId());
}

string contactClassName(EContactClass contact_class)
{
    switch(contact_class)
    {
    case EContactClass::Creature: return tr("sonar", "Creature");
    case EContactClass::Vehicle: return tr("sonar", "Vehicle");
    case EContactClass::Structure: return tr("sonar", "Structure");
    case EContactClass::Mine: return tr("sonar", "Mine");
    case EContactClass::Hostile: return tr("sonar", "Hostile");
    case EContactClass::Torpedo: return tr("sonar", "Torpedo");
    case EContactClass::Undiscovered:
    case EContactClass::Unknown: break;
    }
    return tr("sonar", "Unknown");
}

string contactName(P<SpaceObject> obj)
{
    P<ShipTemplateBasedObject> ship = obj;
    if (ship && my_spaceship && !isCreature(obj) && my_spaceship->isFriendly(obj))
        return ship->getTypeName();
    return contactClassName(contactClass(obj));
}

bool sonarSees(glm::vec2 sonar, glm::vec2 target, float target_radius)
{
    return !gameGlobalInfo || seabedLineOfSight(gameGlobalInfo->seabed_seed, gameGlobalInfo->seabed_features, sonar, target,
        seabed_listener_height * seabed_relief, target_radius + sonar_clearance);
}

float contactPixels(float radius, float scale)
{
    const float smallest = my_spaceship ? 3.0f : 13.0f;     // the GM has to find and click things, from much farther out
    return std::max(radius * scale, smallest);
}

// White, magenta, cyan, blue, violet and lime: apart from the seabed colours of every scope (seabedReturnColor).
glm::u8vec4 contactColor(EContactClass contact_class)
{
    switch(contact_class)
    {
    case EContactClass::Creature: return {40, 210, 255, 255};
    case EContactClass::Vehicle: return {60, 110, 255, 255};
    case EContactClass::Structure: return {185, 110, 255, 255};
    case EContactClass::Mine: return {150, 255, 40, 255};
    case EContactClass::Hostile:
    case EContactClass::Torpedo: return {255, 60, 200, 255};
    case EContactClass::Undiscovered:
    case EContactClass::Unknown: break;
    }
    return {255, 255, 255, 255};
}

void drawContactLabel(sp::RenderTarget& renderer, glm::vec2 position, string text, float size, sp::Font* font, glm::u8vec4 color)
{
    for(glm::vec2 offset : {glm::vec2(-1.5f, 0.0f), glm::vec2(1.5f, 0.0f), glm::vec2(0.0f, -1.5f), glm::vec2(0.0f, 1.5f)})
        renderer.drawText(sp::Rect(position.x + offset.x, position.y + offset.y, 0, 0), text, sp::Alignment::Center, size, font, glm::u8vec4(0, 0, 0, 220));
    renderer.drawText(sp::Rect(position.x, position.y, 0, 0), text, sp::Alignment::Center, size, font, color);
}
