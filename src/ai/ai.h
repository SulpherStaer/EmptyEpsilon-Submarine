#ifndef AI_H
#define AI_H

#include "nonCopyable.h"
#include "pathPlanner.h"

class CpuShip;

// Base of all ship AIs: follows orders and attacks head on. ShipAI objects only exist on the server.
class ShipAI : sp::NonCopyable
{
protected:
    // Seconds until the AI may fire its next missile
    float missile_fire_delay;
    bool has_missiles;
    float short_range;
    float long_range;
    float relay_range;

    enum class EWeaponDirection
    {
        Front,
        Left,
        Right,
        Side,
        Rear
    };
    EWeaponDirection weapon_direction;

    float update_target_delay;

    PathPlanner pathPlanner;
public:
    CpuShip* owner;

    ShipAI(CpuShip* owner);
    virtual ~ShipAI() = default;

    virtual void run(float delta);

    // When true, the CpuShip may replace this AI object with another AI.
    virtual bool canSwitchAI();


    virtual void drawOnGMRadar(sp::RenderTarget& renderer, glm::vec2 draw_position, float scale);
protected:
    virtual void updateWeaponState(float delta);
    virtual void updateTarget();
    virtual void runOrders();
    virtual void runAttack(P<SpaceObject> target);
    virtual void flyTowards(glm::vec2 target, float keep_distance = 100.0);
    virtual void flyFormation(P<SpaceObject> target, glm::vec2 offset);

    P<SpaceObject> findBestTarget(glm::vec2 position, float radius);
    float targetScore(P<SpaceObject> target);

    bool betterTarget(P<SpaceObject> new_target, P<SpaceObject> current_target);

    // The angle to fire a missile at, or infinity to hold fire.
    float calculateFiringSolution(P<SpaceObject> target, int tube_index);
    P<SpaceObject> findBestMissileRestockTarget(glm::vec2 position, float radius);

    static float getMissileWeaponStrength(EMissileWeapons type)
    {
        switch(type)
        {
        case MW_Decoy:
            return 0;
        default:
            return 35;
        }
    }
};

#endif//AI_H
