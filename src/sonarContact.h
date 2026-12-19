#ifndef SONAR_CONTACT_H
#define SONAR_CONTACT_H

#include "graphics/renderTarget.h"
#include "spaceObjects/spaceObject.h"

// What the crew takes a sonar contact for. Every scope uses these functions, so all stations show the same thing.
// Torpedoes and the own side's vehicles, bases and mines are recognised by themselves. Anything else is Undiscovered,
// an echo in the seabed's colours, until the Sonar station picks a type (PlayerSpaceship::commandSetSonarLabel), and
// that counts even when it is wrong. The type only shows as the contact's colour. Text appears on a scope only where
// Sonar typed a name.
enum class EContactClass : int32_t
{
    Undiscovered,
    Unknown,
    Creature,
    Vehicle,
    Structure,
    Mine,
    Hostile,    // the last one Sonar can pick
    Torpedo
};

// What Sonar can pick, in the order the stations show it.
static constexpr EContactClass contact_types[] = {EContactClass::Unknown, EContactClass::Hostile, EContactClass::Creature,
    EContactClass::Vehicle, EContactClass::Structure, EContactClass::Mine};

static constexpr float kraken_mouth = 0.75f;    // how far in front of its centre a kraken's arms grow, as a fraction of its radius

bool isCreature(P<SpaceObject> obj);
bool isFishSchool(P<SpaceObject> obj);
bool isKrakenArm(P<SpaceObject> obj);
bool isKrakenBody(P<SpaceObject> obj);
P<SpaceObject> krakenBodyFor(P<SpaceObject> arm);
P<SpaceObject> contactOwner(P<SpaceObject> obj);    // a kraken arm's body; any other object is its own contact
float contactHeading(P<SpaceObject> obj);           // degrees; a kraken's arm points away from its body, whatever way its tip turns

string sonarTrace(P<SpaceObject> obj);              // the picture a ping shows of it, or "" for what has none

EContactClass trueContactClass(P<SpaceObject> obj); // what it really is
EContactClass contactClass(P<SpaceObject> obj);     // what the crew takes it for
string contactClassName(EContactClass contact_class);
string contactName(P<SpaceObject> obj);             // the type in words; the own side's contacts by their template

// Everything the own sub's passive sonar hears, except torpedoes, which have their own warning.
std::vector<P<SpaceObject>> heardObjects();
bool isHeard(P<SpaceObject> obj);

// Whether rock leaves the sound path between a sonar and something at target clear.
bool sonarSees(glm::vec2 sonar, glm::vec2 target, float target_radius);

glm::u8vec4 contactColor(EContactClass contact_class);
// Half the size in pixels of a contact's picture, on the scopes and on the GM's map: true to size, so pictures touch when
// hulls do. Only a speck too small to see is enlarged.
float contactPixels(float radius, float scale);
// Text with a dark edge, readable over any terrain.
void drawContactLabel(sp::RenderTarget& renderer, glm::vec2 position, string text, float size, sp::Font* font, glm::u8vec4 color);

#endif//SONAR_CONTACT_H
