#ifndef SONAR_CONTACT_H
#define SONAR_CONTACT_H

#include "graphics/renderTarget.h"
#include "spaceObjects/spaceObject.h"

// What the crew takes a sonar contact for. Every scope uses these functions, so all stations show the same thing.
// Torpedoes and the own side's vehicles, bases and mines are recognised by themselves. Anything else is Unknown until
// the Sonar station labels it (PlayerSpaceship::commandSetSonarLabel), and the label counts even when it is wrong.
enum class EContactClass : int32_t
{
    Unknown,
    Creature,
    Vehicle,
    Structure,
    Mine,
    Torpedo
};

static constexpr float kraken_mouth = 0.75f;    // how far in front of its centre a kraken's arms grow, as a fraction of its radius

bool isCreature(P<SpaceObject> obj);
bool isKrakenArm(P<SpaceObject> obj);
bool isKrakenBody(P<SpaceObject> obj);
P<SpaceObject> krakenBodyFor(P<SpaceObject> arm);
P<SpaceObject> contactOwner(P<SpaceObject> obj);    // a kraken arm's body; any other object is its own contact
float contactHeading(P<SpaceObject> obj);           // degrees; a kraken's arm points away from its body, whatever way its tip turns

string sonarTrace(P<SpaceObject> obj);              // the picture a ping shows of it, or "" for what has none

EContactClass trueContactClass(P<SpaceObject> obj); // what it really is
EContactClass contactClass(P<SpaceObject> obj);     // what the crew takes it for
bool isIdentified(P<SpaceObject> obj);
string contactClassName(EContactClass contact_class);
string contactName(P<SpaceObject> obj);             // the label; the own side's contacts by their type

// Whether rock leaves the sound path between a sonar and something at target clear.
bool sonarSees(glm::vec2 sonar, glm::vec2 target, float target_radius);

glm::u8vec4 contactColor(EContactClass contact_class);
// The outline around a contact: each class has its own form, so colour is not the only cue. size: half its width in pixels.
void drawContactMarker(sp::RenderTarget& renderer, EContactClass contact_class, glm::vec2 position, float size);
// Text with a dark edge, readable over any terrain.
void drawContactLabel(sp::RenderTarget& renderer, glm::vec2 position, string text, float size, sp::Font* font, glm::u8vec4 color);

#endif//SONAR_CONTACT_H
