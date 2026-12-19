#ifndef WEAPON_TUBE_H
#define WEAPON_TUBE_H

#include "nonCopyable.h"
#include "shipTemplate.h"

class SpaceShip;

enum EWeaponTubeState
{
    WTS_Empty,
    WTS_Loading,
    WTS_Loaded,
    WTS_Unloading
};

class WeaponTube : sp::NonCopyable
{
public:
    WeaponTube();

    void setParent(SpaceShip* parent);
    void setIndex(int index);

    float getLoadTimeConfig();
    void setLoadTimeConfig(float load_time);

    void setDirection(float direction);
    float getDirection();

    void startLoad(EMissileWeapons type);
    void startUnload();
    // target_angle: the world angle in degrees that the missile turns to
    void fire(float target_angle);

    bool canLoad(EMissileWeapons type);
    bool canOnlyLoad(EMissileWeapons type);
    void allowLoadOf(EMissileWeapons type);
    void disallowLoadOf(EMissileWeapons type);

    void setSize(EMissileSizes size);
    EMissileSizes getSize();

    void forceUnload();

    void update(float delta);

    bool isEmpty();
    bool isLoaded();
    bool isLoading();
    bool isUnloading();

    float getLoadProgress();
    float getUnloadProgress();

    EMissileWeapons getLoadType();

    string getTubeName(); //Named after the direction it points in

    //The world angle the missile has to turn to to hit the target, or infinity when there is no solution.
    float calculateFiringSolution(P<SpaceObject> target);
private:
    void spawnProjectile(float target_angle);

    SpaceShip* parent;
    int tube_index;

    //Configuration
    float load_time;
    uint32_t type_allowed_mask;
    float direction;

    //Runtime state
    EMissileWeapons type_loaded;

    EMissileSizes size;
    EWeaponTubeState state;
    float delay;
};

#endif//WEAPON_TUBE_H
