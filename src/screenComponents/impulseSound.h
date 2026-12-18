#ifndef IMPULSE_SOUND_H
#define IMPULSE_SOUND_H

#include "stringImproved.h"
#include <map>

// What the crew hears inside the sub: the sea all around, the own engine, the propeller of another sub that passive
// sonar would pick up, and every sonar ping. Runs where the crew's speakers are: the main screen and Single Pilot.
class ImpulseSound
{
private:
    class Loop
    {
    public:
        int id = -1;
        string file;
        void update(string wanted_file, float volume, float pitch);
        void stop();
    };

    bool enabled;
    bool main_screen;
    float volume;
    Loop sea;
    Loop engine;
    Loop other_sub;
    std::map<int32_t, int32_t> ping_counts;     // by multiplayer id

    void playPings();
    void updateOtherSub();
public:
    // main_screen: plays the pings even when the engine sound is turned off.
    ImpulseSound(bool enabled, bool main_screen);
    ~ImpulseSound();

    void stop();
    void update(float delta);
};

#endif//IMPULSE_SOUND_H
