#include "impulseSound.h"
#include "main.h"
#include "playerInfo.h"
#include "spaceObjects/playerSpaceship.h"
#include "preferenceManager.h"
#include "soundManager.h"
#include <algorithm>
#include <cmath>

// Volumes in percent at the options menu's default engine volume (50).
static constexpr float engine_idle_volume = 15.0f;
static constexpr float engine_full_volume = 90.0f;
static constexpr float ping_half_distance = 6000.0f;    // another sub's ping sounds half as loud this far away
static constexpr float ping_faintest_volume = 12.0f;    // a ping carries across the whole map

void ImpulseSound::Loop::update(string wanted_file, float volume, float pitch)
{
    if (wanted_file != file)
        stop();
    if (id < 0)
    {
        file = wanted_file;
        id = soundManager->playSound(file, pitch, volume, true);
    }
    if (id < 0)
        return;     // all sound channels are busy; try again next frame
    soundManager->setSoundVolume(id, volume);
    soundManager->setSoundPitch(id, pitch);
}

void ImpulseSound::Loop::stop()
{
    if (id >= 0)
        soundManager->stopSound(id);
    id = -1;
}

ImpulseSound::ImpulseSound(bool enabled, bool main_screen)
: enabled(enabled), main_screen(main_screen), volume(PreferencesManager::get("impulse_sound_volume", "50").toInt() / 50.0f)
{
}

ImpulseSound::~ImpulseSound()
{
    if (soundManager)
        stop();
}

void ImpulseSound::stop()
{
    engine.stop();
}

void ImpulseSound::playPings()
{
    foreach(SpaceObject, obj, space_object_list)
    {
        P<SpaceShip> ship = obj;
        if (!ship)
            continue;
        int32_t count = ship->getSonarPingCount();
        auto known = ping_counts.find(obj->getMultiplayerId());
        // The first sighting only syncs the counter, so opening the screen does not replay old pings.
        if (known != ping_counts.end() && known->second != count)
        {
            if (obj == my_spaceship)
            {
                soundManager->playSound("sfx/customFrontier/sonar-ping.wav");
            }else{
                float ratio = glm::length(obj->getPosition() - my_spaceship->getPosition()) / ping_half_distance;
                soundManager->playSound("sfx/customFrontier/passive-ping.wav", 1.0f, std::max(ping_faintest_volume, 100.0f / (1.0f + ratio * ratio)));
            }
        }
        ping_counts[obj->getMultiplayerId()] = count;
    }
}

void ImpulseSound::update(float delta)
{
#ifndef __ANDROID__
    if (!my_spaceship || !(enabled || main_screen))
        return;

    // Torpedo launches and explosions sound from where they happen. The 3D view sets this too, but not every screen has one.
    soundManager->setListenerPosition(my_spaceship->getPosition(), my_spaceship->getRotation());
    playPings();
    if (!enabled || volume <= 0.0f)
        return;
    // A damaged or unpowered engine is quieter and slower, and a dead one silent.
    float ability = std::clamp(std::min(my_spaceship->getSystemEffectiveness(SYS_Impulse), my_spaceship->getSystemPower(SYS_Impulse)), 0.0f, 1.0f);
    float impulse = std::min(std::abs(my_spaceship->current_impulse), 1.0f);
    engine.update(my_spaceship->impulse_sound_file, (engine_idle_volume + (engine_full_volume - engine_idle_volume) * impulse) * ability * volume,
        0.75f + 0.45f * impulse);
#endif
}
