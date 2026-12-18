#ifndef MINE_H
#define MINE_H

#include "spaceObject.h"

class Mine : public SpaceObject, public Updatable
{
    constexpr static float blastRange = 550.0f;     // wider than trigger_range: a vehicle still moves during triggerDelay
    constexpr static float triggerDelay = 1.0f;
    constexpr static float damage = 35.0f;          // a sub's own torpedo: a large HomingMissile

    ScriptSimpleCallback on_destruction;

public:
    constexpr static float trigger_range = 400.0f;  // from the mine's centre to a vehicle's centre

    P<SpaceObject> owner;
    bool triggered;       //Only valid on server.
    float triggerTimeout; //Only valid on server.
    float ejectTimeout;   //Only valid on server.
    bool exploded = false; //Only valid on server.
    float particleTimeout;

    Mine();
    virtual ~Mine();

    virtual void draw3D() override;
    virtual void draw3DTransparent() override;
    virtual void drawOnRadar(sp::RenderTarget& renderer, glm::vec2 position, float scale, float rotation, bool long_range) override;
    virtual void drawOnGMRadar(sp::RenderTarget& renderer, glm::vec2 position, float scale, float rotation, bool long_range) override;
    virtual void update(float delta) override;

    virtual bool canBeTargetedBy(P<SpaceObject> other) override;
    virtual void takeDamage(float damage_amount, DamageInfo info) override;
    void eject();
    void explode();
    void onDestruction(ScriptSimpleCallback callback);

    P<SpaceObject> getOwner();
    virtual std::unordered_map<string, string> getGMInfo() override;
    virtual string getExportLine() override { return "Mine():setFaction(\"" + getFaction() + "\"):setPosition(" + string(getPosition().x, 0) + ", " + string(getPosition().y, 0) + ")"; }

private:
    bool isVehicleClose();

    const MissileWeaponData& data;
};

#endif//MINE_H
