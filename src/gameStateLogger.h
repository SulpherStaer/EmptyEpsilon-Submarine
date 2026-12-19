#ifndef GAME_STATE_LOGGER_H
#define GAME_STATE_LOGGER_H

#include "Updatable.h"

class SpaceObject;
class SpaceShip;
class SpaceStation;
class MissileWeapon;
class JSONGenerator;
/*
 * Writes the state of all game objects to a log file, once per logging_interval, for analysis after the game.
 */
class GameStateLogger : public Updatable
{
public:
    GameStateLogger();
    virtual ~GameStateLogger();

    void start();
    void stop();

    virtual void update(float delta) override;

private:
    FILE* log_file;
    float logging_interval;
    float logging_delay;
    float start_time;
    std::map<int, glm::vec2> static_objects;

    void logGameState();
    bool isStatic(P<SpaceObject> obj);
    void writeObjectEntry(JSONGenerator& json, P<SpaceObject> obj);
    void writeShipEntry(JSONGenerator& json, P<SpaceShip> obj);
    void writeStationEntry(JSONGenerator& json, P<SpaceStation> obj);
    void writeMissileEntry(JSONGenerator& json, P<MissileWeapon> missile);
};

#endif//GAME_STATE_LOGGER_H
