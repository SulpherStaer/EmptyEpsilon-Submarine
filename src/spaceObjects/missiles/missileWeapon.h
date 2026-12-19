#ifndef MISSILE_WEAPON_H
#define MISSILE_WEAPON_H

#include "spaceObjects/spaceObject.h"

/* Base class of all missiles: targeting, movement and lifetime */
class MissileWeapon : public SpaceObject, public Updatable
{
protected:
    const MissileWeaponData& data;

    float lifetime; //sec

    bool launch_sound_played;

public:
    P<SpaceObject> owner; //Only valid on server.
    int32_t owner_id = -1;  // the owner for clients, so a sub's scopes can plot its own torpedoes
    int32_t target_id;
    float target_angle;
    // Set by the missile size. A larger missile does more damage, but flies and turns slower.
    float category_modifier;

    MissileWeapon(string multiplayer_name, const MissileWeaponData& data);

    virtual void drawOnRadar(sp::RenderTarget& renderer, glm::vec2 position, float scale, float rotation, bool long_range) override;
    virtual void update(float delta) override;

    virtual void collide(Collisionable* target, float force) override;
    virtual void takeDamage(float damage_amount, DamageInfo info) override {
        if (info.type != DT_Kinetic) destroy();
    }

    //Called when the missile hits something (could be the target, or something else). Missile is destroyed afterwards.
    virtual void hitObject(P<SpaceObject> object) = 0;

    // World positions from here to the end of its run on its current course, one per second of travel.
    std::vector<glm::vec2> plotCourse();

    bool isHoming();    // close enough to its target to steer at it

    P<SpaceObject> getOwner();
    P<SpaceObject> getTarget();
    void setTarget(P<SpaceObject> target);
    float getLifetime();
    void setLifetime(float lifetime);
    EMissileSizes getMissileSize();
    void setMissileSize(EMissileSizes missile_size);

    virtual std::unordered_map<string, string> getGMInfo() override;
private:
    void updateMovement();
    void chaseDecoy();
};

#endif//MISSILE_WEAPON_H
