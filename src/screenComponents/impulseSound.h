#ifndef IMPULSE_SOUND_H
#define IMPULSE_SOUND_H

#include "stringImproved.h"
#include <map>

// What the crew hears inside the sub: the own engine and every sonar ping. Runs where the crew's speakers are:
// the main screen and Single Pilot.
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
    Loop engine;
    std::map<int32_t, int32_t> ping_counts;     // by multiplayer id

    void playPings();
public:
    // main_screen: plays the pings even when the engine sound is turned off.
    ImpulseSound(bool enabled, bool main_screen);
    ~ImpulseSound();

    void stop();
    void update(float delta);
};

#endif//IMPULSE_SOUND_H
