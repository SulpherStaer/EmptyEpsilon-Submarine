#ifndef FIGHTER_AI_H
#define FIGHTER_AI_H

#include "ai.h"

class FighterAI : public ShipAI
{
    enum
    {
        dive,
        evade
    } attack_state;
    float timeout;
    float evade_direction = 0.0f;
    float aggression;
public:
    FighterAI(CpuShip* owner);

    virtual bool canSwitchAI() override;

    virtual void run(float delta) override;
    virtual void runOrders() override;
    virtual void runAttack(P<SpaceObject> target) override;
};


#endif//FIGHTER_AI_H
