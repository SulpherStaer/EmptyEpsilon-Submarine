#ifndef MISSILE_WEAPON_DATA_H
#define MISSILE_WEAPON_DATA_H

#include "scriptInterface.h"
#include "multiplayer.h"


enum EMissileWeapons
{
    MW_None = -1,
    MW_Homing = 0,
    MW_Mine,
    MW_Decoy,
    MW_Count
};

enum EMissileSizes
{
    MS_Small = 0,
    MS_Medium = 1,
    MS_Large = 2,
};
REGISTER_MULTIPLAYER_ENUM(EMissileSizes);
string getMissileSizeString(EMissileSizes size);

template<> void convert<EMissileWeapons>::param(lua_State* L, int& idx, EMissileWeapons& es);
template<> int convert<EMissileWeapons>::returnType(lua_State* L, EMissileWeapons es);
template <> void convert<EMissileSizes>::param(lua_State* L, int& idx, EMissileSizes& es);
template<> int convert<EMissileSizes>::returnType(lua_State* L, EMissileSizes es);

class MissileWeaponData
{
public:
    MissileWeaponData(float speed, float turnrate, float lifetime, glm::u8vec4 color, float homing_range, string fire_sound);

    float speed; //meter/sec
    float turnrate; //deg/sec

    float lifetime; //sec
    glm::u8vec4 color;
    float homing_range;

    string fire_sound;

    static const MissileWeaponData& getDataFor(EMissileWeapons type);

    static float convertSizeToCategoryModifier(EMissileSizes size);
    static EMissileSizes convertCategoryModifierToSize(float size);
};
#endif//MISSILE_WEAPON_DATA_H
