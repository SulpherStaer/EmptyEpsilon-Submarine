#include <algorithm>
#include "missileWeapon.h"
#include "decoy.h"
#include "particleEffect.h"
#include "spaceObjects/explosionEffect.h"
#include "random.h"
#include "multiplayer_server.h"
#include "multiplayer_client.h"
#include "soundManager.h"
#include "gameGlobalInfo.h"

#include "i18n.h"


/// A MissileWeapon is a self-propelled weapon that can be fired from a WeaponTube at either a target SpaceObject or on a trajectory.
/// MissileWeapons that can explode detonate with a blast radius at either the end of its lifetime or upon collision with another collisionable SpaceObject.
/// MissileWeapon-class objects can't be created directly. Use these functions with subclasses derived from MissileWeapon, such as HomingMissile.
/// (While also launchable from WeaponTubes, Mines are not MissileWeapons. See the Mine class.)
REGISTER_SCRIPT_SUBCLASS_NO_CREATE(MissileWeapon, SpaceObject)
{
  /// Returns this MissileWeapon owner's SpaceObject.
  /// Example: missile:getOwner()
  REGISTER_SCRIPT_CLASS_FUNCTION(MissileWeapon, getOwner);
  /// Returns this MissileWeapon's target.
  /// Example: missile:getTarget()
  REGISTER_SCRIPT_CLASS_FUNCTION(MissileWeapon, getTarget);
  /// Sets this MissileWeapon's target.
  /// The target must already exist. If it does not, this has no effect.
  /// MissileWeapon:setTarget() does NOT check whether the target can be targeted by a player.
  /// Example: missile:setTarget(enemy)
  REGISTER_SCRIPT_CLASS_FUNCTION(MissileWeapon, setTarget);
  /// Returns this MissileWeapon's lifetime, in seconds.
  /// Example: missile:getLifetime()
  REGISTER_SCRIPT_CLASS_FUNCTION(MissileWeapon, getLifetime);
  /// Sets this MissileWeapon's lifetime, in seconds.
  /// A missile that can explode does so at the end of its lifetime if it don't hit another collisionable SpaceObject first.
  /// Example: missile:setLifetime(5.0)
  REGISTER_SCRIPT_CLASS_FUNCTION(MissileWeapon, setLifetime);
  /// Returns this MissileWeapon's size as an EMissileSizes string.
  /// Example: missile:getMissileSize()
  REGISTER_SCRIPT_CLASS_FUNCTION(MissileWeapon, getMissileSize);
  /// Sets this MissileWeapon's size.
  /// Size modifies a missile's maneuverability, speed, blast radius, lifetime, and damage.
  /// Smaller missiles are weaker, faster, and more nimble. Larger missiles are more powerful, slower, and have a longer lifetime.
  /// Example: missile:setMissileSize("large") -- sets this missile to be large
  REGISTER_SCRIPT_CLASS_FUNCTION(MissileWeapon, setMissileSize);
}

MissileWeapon::MissileWeapon(string multiplayer_name, const MissileWeaponData& data)
: SpaceObject(10, multiplayer_name), data(data)
{
    target_id = -1;
    target_angle = 0;
    category_modifier = 1;
    lifetime = data.lifetime;

    registerMemberReplication(&target_id);
    registerMemberReplication(&owner_id);
    registerMemberReplication(&target_angle);
    registerMemberReplication(&category_modifier);

    launch_sound_played = false;
}

void MissileWeapon::drawOnRadar(sp::RenderTarget& renderer, glm::vec2 position, float scale, float rotation, bool long_range)
{
    if (long_range) return;

    renderer.drawRotatedSprite("radar/missile.png", position, 32 * (0.25f + 0.25f * category_modifier), getRotation()-rotation, data.color);
}

void MissileWeapon::update(float delta)
{
    if (game_server)
        chaseDecoy();
    updateMovement();
    if (game_server && owner)
        owner_id = owner->getMultiplayerId();

    // Small missiles have a larger speed & rotational speed, large ones are slower and turn less fast
    float size_speed_modifier = 1 / category_modifier;

    if (!launch_sound_played)
    {
        soundManager->playSound(data.fire_sound, getPosition(), 400.0, 0.6);
        launch_sound_played = true;
    }

    // Since we do want the range to remain the same, ensure that slow missiles don't die down as fast.
    lifetime -= delta * size_speed_modifier;
    if (lifetime < 0 && isServer())
    {
        destroy();
    }
    else if (isServer() && gameGlobalInfo && gameGlobalInfo->isSeabedWall(getPosition()))
    {
        P<ExplosionEffect> explosion = new ExplosionEffect();
        explosion->setSize(category_modifier * 30.0f);
        explosion->setPosition(getPosition());
        explosion->setOnRadar(true);
        destroy();
    }
    setVelocity(vec2FromAngle(getRotation()) * data.speed * size_speed_modifier);

    if (delta > 0)
    {
        ParticleEngine::spawn(glm::vec3(getPosition().x, getPosition().y, 0), glm::vec3(getPosition().x, getPosition().y, 0), glm::vec3(1, 0.8, 0.8), glm::vec3(0, 0, 0), 5, 20, 5.0);
    }
}

void MissileWeapon::collide(Collisionable* target, float force)
{
    if (!game_server)
    {
        return;
    }
    P<SpaceObject> object = P<Collisionable>(target);
    if (!object || object == owner)
        return;
    // A torpedo whose sub is gone has no owner to ask for, but still hits what it chases.
    if (object != getTarget() && !object->canBeTargetedBy(owner))
    {
        return;
    }

    hitObject(object);
    destroy();
}

// A homing torpedo takes the first decoy of another side in its homing range for its target, and keeps it.
void MissileWeapon::chaseDecoy()
{
    if (data.homing_range <= 0.0f || P<Decoy>(getTarget()))
        return;
    glm::vec2 reach(data.homing_range, data.homing_range);
    PVector<Collisionable> nearby = CollisionManager::queryArea(getPosition() - reach, getPosition() + reach);
    foreach(Collisionable, object, nearby)
    {
        P<Decoy> decoy = object;
        if (decoy && !decoy->isFriendly(this) && glm::length(decoy->getPosition() - getPosition()) < data.homing_range)
        {
            setTarget(decoy);
            return;
        }
    }
}

void MissileWeapon::updateMovement()
{
    if (data.turnrate > 0.0f)
    {
        if (isHoming())
            target_angle = vec2ToAngle(getTarget()->getPosition() - getPosition());
        // Small missiles have a larger speed & rotational speed, large ones are slower and turn less fast
        float size_speed_modifier = 1 / category_modifier;

        float angle_diff = angleDifference(getRotation(), target_angle);

        if (angle_diff > 1.0f)
            setAngularVelocity(data.turnrate * size_speed_modifier);
        else if (angle_diff < -1.0f)
            setAngularVelocity(data.turnrate * -1.0f * size_speed_modifier);
        else
            setAngularVelocity(angle_diff * data.turnrate * size_speed_modifier);
    }
}

bool MissileWeapon::isHoming()
{
    P<SpaceObject> target = getTarget();
    if (!target || data.homing_range <= 0.0f)
        return false;
    float range = data.homing_range + target->getRadius();
    return glm::length2(target->getPosition() - getPosition()) < range * range;
}

std::vector<glm::vec2> MissileWeapon::plotCourse()
{
    std::vector<glm::vec2> course{getPosition()};
    float heading = getRotation();
    float turn = data.turnrate / category_modifier;     // per second, as in updateMovement
    for(float seconds = lifetime * category_modifier; seconds > 0.0f; seconds -= 1.0f)
    {
        heading += std::clamp(angleDifference(heading, target_angle), -turn, turn);
        course.push_back(course.back() + vec2FromAngle(heading) * (data.speed / category_modifier * std::min(seconds, 1.0f)));
        if (gameGlobalInfo && gameGlobalInfo->isSeabedWall(course.back()))
            break;      // it blows up against the rock
    }
    return course;
}

P<SpaceObject> MissileWeapon::getOwner()
{
    // Owner is assigned by the weapon tube upon firing.
    if (game_server)
    {
        return owner;
    }

    LOG(ERROR) << "MissileWeapon::getOwner(): owner not replicated to clients.";
    return nullptr;
}

P<SpaceObject> MissileWeapon::getTarget()
{
    if (game_server)
        return game_server->getObjectById(target_id);
    return game_client->getObjectById(target_id);
}

void MissileWeapon::setTarget(P<SpaceObject> target)
{
    if (!target)
    {
        return;
    }
    target_id = target->getMultiplayerId();
}

float MissileWeapon::getLifetime()
{
    return lifetime;
}

void MissileWeapon::setLifetime(float lifetime)
{
    this->lifetime = lifetime;
}

EMissileSizes MissileWeapon::getMissileSize()
{
    return MissileWeaponData::convertCategoryModifierToSize(category_modifier);
}

void MissileWeapon::setMissileSize(EMissileSizes missile_size)
{
    category_modifier = MissileWeaponData::convertSizeToCategoryModifier(missile_size);
}

std::unordered_map<string, string> MissileWeapon::getGMInfo()
{
    std::unordered_map<string, string> ret;

    if (owner)
    {
        ret[trMark("gm_info", "Owner")] = owner->getCallSign();
    }

    P<SpaceObject> target = game_server->getObjectById(target_id);

    if (target)
    {
        ret[trMark("gm_info", "Target")] = target->getCallSign();
    }

    ret[trMark("gm_info", "Faction")] = getLocaleFaction();
    ret[trMark("gm_info", "Lifetime")] = lifetime;
    ret[trMark("gm_info", "Size")] = getMissileSize();

    return ret;
}
