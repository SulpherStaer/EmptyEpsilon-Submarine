#ifndef DECOY_H
#define DECOY_H

#include "missileWeapon.h"

// A noisemaker: homing torpedoes of the other side go for it instead of their target (MissileWeapon::chaseDecoy).
class Decoy : public MissileWeapon
{
public:
    Decoy();

    virtual bool canBeTargetedBy(P<SpaceObject> other) override;
    virtual void collide(Collisionable* target, float force) override {}
    virtual void hitObject(P<SpaceObject> object) override {}
    virtual void takeDamage(float damage_amount, DamageInfo info) override;
};

#endif//DECOY_H
