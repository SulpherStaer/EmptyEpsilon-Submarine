#include "decoy.h"
#include "sonarContact.h"

static constexpr float decoy_radius = 60.0f;    // large enough for a torpedo to hit; on sonar a small, noisy vehicle

/// A Decoy is a noisemaker that swims away from the sub that fired it and draws in homing torpedoes that aren't friendly to it.
/// It does no damage, passes through everything, and is gone when a torpedo hits it or its lifetime ends.
/// Load it into a weapon tube as "Decoy".
/// Example: decoy = Decoy():setPosition(1000,1000):setFaction("Human Navy")
REGISTER_SCRIPT_SUBCLASS(Decoy, MissileWeapon)
{
  //registered for typeName and creation
}

REGISTER_MULTIPLAYER_CLASS(Decoy, "Decoy");
Decoy::Decoy()
: MissileWeapon("Decoy", MissileWeaponData::getDataFor(MW_Decoy))
{
    setRadius(decoy_radius);
}

// Creatures don't care about it, and its own side's torpedoes pass it.
bool Decoy::canBeTargetedBy(P<SpaceObject> other)
{
    return other && !isFriendly(other) && !isCreature(other);
}

void Decoy::takeDamage(float damage_amount, DamageInfo info)
{
    if (damage_amount > 0.0f)
        destroy();
}
