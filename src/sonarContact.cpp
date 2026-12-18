#include <i18n.h>
#include "sonarContact.h"
#include "main.h"
#include "gameGlobalInfo.h"
#include "playerInfo.h"
#include "seabed.h"
#include "vectorUtils.h"
#include "spaceObjects/mine.h"
#include "spaceObjects/playerSpaceship.h"
#include "spaceObjects/scanProbe.h"
#include "spaceObjects/missiles/missileWeapon.h"
#include <vector>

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

bool isKrakenArm(P<SpaceObject> obj)
{
    return hasTrace(obj, "radar/creature_tentacle");
}

bool isKrakenBody(P<SpaceObject> obj)
{
    return hasTrace(obj, "radar/creature_kraken");
}

// A whale returns a sub's echo, so only the way it moves gives it away. The GM's map shows its own radar trace.
string sonarTrace(P<SpaceObject> obj)
{
    P<ShipTemplateBasedObject> ship = obj;
    if (!ship)
        return "";
    return hasTrace(obj, "radar/creature_whale") ? string("radar/sub.png") : ship->radar_trace;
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
    if (P<MissileWeapon>(obj))
        return EContactClass::Torpedo;
    if (P<Mine>(obj))
        return EContactClass::Mine;
    if (isCreature(obj))
        return EContactClass::Creature;
    if (P<SpaceShip>(obj) || P<ScanProbe>(obj))
        return EContactClass::Vehicle;
    return EContactClass::Structure;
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

bool isIdentified(P<SpaceObject> obj)
{
    return contactClass(obj) != EContactClass::Unknown;
}

string contactClassName(EContactClass contact_class)
{
    switch(contact_class)
    {
    case EContactClass::Creature: return tr("sonar", "Creature");
    case EContactClass::Vehicle: return tr("sonar", "Vehicle");
    case EContactClass::Structure: return tr("sonar", "Structure");
    case EContactClass::Mine: return tr("sonar", "Mine");
    case EContactClass::Torpedo: return tr("sonar", "Torpedo");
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

// Magenta, cyan, blue and violet: none of them occurs in the seabed colours of any scope (seabedReturnColor).
glm::u8vec4 contactColor(EContactClass contact_class)
{
    switch(contact_class)
    {
    case EContactClass::Creature: return {40, 210, 255, 255};
    case EContactClass::Vehicle: return {60, 110, 255, 255};
    case EContactClass::Structure:
    case EContactClass::Mine: return {185, 110, 255, 255};
    case EContactClass::Torpedo: return {255, 255, 255, 255};
    case EContactClass::Unknown: break;
    }
    return {255, 60, 200, 255};
}

static void drawOutline(sp::RenderTarget& renderer, const std::vector<glm::vec2>& corners, float thickness, glm::u8vec4 color)
{
    for(size_t index = 0; index < corners.size(); index++)
    {
        glm::vec2 from = corners[index];
        glm::vec2 to = corners[(index + 1) % corners.size()];
        glm::vec2 along = glm::normalize(to - from) * thickness * 0.5f;
        glm::vec2 side(-along.y, along.x);
        renderer.drawTriangleStrip({from - along + side, from - along - side, to + along + side, to + along - side}, color);
    }
}

void drawContactMarker(sp::RenderTarget& renderer, EContactClass contact_class, glm::vec2 position, float size)
{
    const glm::u8vec4 dark(0, 0, 0, 200);
    const glm::u8vec4 color = contactColor(contact_class);
    std::vector<glm::vec2> corners;
    switch(contact_class)
    {
    case EContactClass::Unknown:
        corners = {{0.0f, -1.3f}, {1.3f, 0.0f}, {0.0f, 1.3f}, {-1.3f, 0.0f}};
        break;
    case EContactClass::Vehicle:
        corners = {{0.0f, -1.7f}, {1.5f, 0.9f}, {-1.5f, 0.9f}};
        break;
    case EContactClass::Structure:
        corners = {{-1.0f, -1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, 1.0f}};
        break;
    case EContactClass::Mine:
        for(int spike = 0; spike < 8; spike++)
        {
            glm::vec2 direction = vec2FromAngle(float(spike) * 45.0f);
            drawOutline(renderer, {position + direction * size, position + direction * (size + 7.0f)}, 5.0f, dark);
            drawOutline(renderer, {position + direction * size, position + direction * (size + 7.0f)}, 2.5f, color);
        }
        [[fallthrough]];
    case EContactClass::Creature:
    case EContactClass::Torpedo:
        renderer.drawCircleOutline(position, size + 1.0f, 5.0f, dark);
        renderer.drawCircleOutline(position, size, 2.5f, color);
        return;
    }
    for(glm::vec2& corner : corners)
        corner = position + corner * size;
    drawOutline(renderer, corners, 5.0f, dark);
    drawOutline(renderer, corners, 2.5f, color);
}

void drawContactLabel(sp::RenderTarget& renderer, glm::vec2 position, string text, float size, sp::Font* font, glm::u8vec4 color)
{
    for(glm::vec2 offset : {glm::vec2(-1.5f, 0.0f), glm::vec2(1.5f, 0.0f), glm::vec2(0.0f, -1.5f), glm::vec2(0.0f, 1.5f)})
        renderer.drawText(sp::Rect(position.x + offset.x, position.y + offset.y, 0, 0), text, sp::Alignment::Center, size, font, glm::u8vec4(0, 0, 0, 220));
    renderer.drawText(sp::Rect(position.x, position.y, 0, 0), text, sp::Alignment::Center, size, font, color);
}
