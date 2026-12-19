#ifndef PASSIVE_SONAR_H
#define PASSIVE_SONAR_H

#include <glm/vec2.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

// Passive sonar maths for the Sonar station's rim markers and Single Pilot. GUI-free, so that
// submarine/tools/passive_sonar_check.cpp can test it.
// Passive only listens: a source gives a bearing and a loudness; the Sonar station estimates a rounded distance from it.
static constexpr float passive_reference_speed = 60.0f;   // world units per second that count as loudness 1 (the Test Sub's full impulse)
static constexpr float passive_half_distance = 8000.0f;   // a source sounds half as loud this far away
static constexpr float passive_quiet_floor = 0.08f;       // sea noise with the own ship stopped
static constexpr float passive_self_noise = 0.5f;         // extra noise at the reference speed: fast is deaf

// True bearing from one point to another: 0 north (-y), 90 east (+x), like the scope and the Lua bearingTo.
inline float passiveBearing(glm::vec2 from, glm::vec2 to)
{
    float bearing = std::atan2(to.x - from.x, from.y - to.y) * 57.2957795f;
    return bearing < 0.0f ? bearing + 360.0f : bearing;
}

// How loud a source sounds: rises with its speed, falls with distance. A stopped source is silent.
inline float passiveLoudness(float speed, float distance)
{
    float ratio = distance / passive_half_distance;
    return (speed / passive_reference_speed) / (1.0f + ratio * ratio);
}

// Background noise level for the own ship's speed.
inline float passiveNoiseFloor(float own_speed)
{
    return passive_quiet_floor + passive_self_noise * std::min(own_speed / passive_reference_speed, 2.0f);
}

// Whether a listener picks a source out of the noise.
static constexpr float passive_threshold = 0.03f;
inline bool passiveHeard(float source_speed, float distance, float listener_speed)
{
    return passiveLoudness(source_speed, distance) - passiveNoiseFloor(listener_speed) * 0.5f >= passive_threshold;
}

// A source at this speed or slower is heard by nobody.
static constexpr float passive_silent_speed = (passive_threshold + passive_quiet_floor * 0.5f) * passive_reference_speed;

// Bangs, by how far away a stopped listener (the sharpest ears there are) still hears them.
static constexpr float passive_loud_bang = 9000.0f;         // an explosion, or scraping along rock
static constexpr float passive_bang = 4500.0f;              // a torpedo leaving its tube, a ram, a bite, the electrified hull

// The same for a listener at speed. A bang thins out with the square of the distance, so it drowns in the listener's own
// noise sooner.
inline float passiveBangReach(float bang_range, float listener_speed)
{
    const float audible = passive_threshold + passiveNoiseFloor(listener_speed) * 0.5f;
    return bang_range * std::sqrt(passive_silent_speed / passive_reference_speed / audible);
}

// How far from the own sub its engine noise bounces back loud enough to show what is there; 0 at a crawl. Only its own crew hears it.
static constexpr float passive_echo_range = 500.0f;         // at the reference speed or faster
inline float passiveEchoReach(float own_speed)
{
    return own_speed <= passive_silent_speed ? 0.0f : passive_echo_range * std::min(own_speed / passive_reference_speed, 1.0f);
}

// Adds a source to a row of bearing bins (bin i covers i * 360 / size degrees) as a bell curve 'width' degrees wide,
// wrapping across 0/360.
inline void passiveAddSource(std::vector<float>& row, float bearing, float level, float width)
{
    int count = int(row.size());
    float bin_width = 360.0f / float(count);
    int reach = int(std::ceil(width * 3.0f / bin_width));
    int centre = int(std::floor(bearing / bin_width));
    for(int offset = -reach; offset <= reach; offset++)
    {
        int bin = ((centre + offset) % count + count) % count;
        // Unwrapped bin bearing, so the distance across 0/360 stays small.
        float difference = ((float(centre + offset) + 0.5f) * bin_width - bearing) / width;
        row[size_t(bin)] += level * std::exp(-0.5f * difference * difference);
    }
}

#endif//PASSIVE_SONAR_H
