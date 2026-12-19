#ifndef SONAR_TERRAIN_H
#define SONAR_TERRAIN_H

#include "seabed.h"
#include <cstddef>

// The seabed picture a sonar scope has built up over its pings. It never fades: a sample stays until a newer ping's
// ring sweeps its spot, in range and with no rock between. GUI-free so submarine/tools/sonar_terrain_check.cpp can test it.
class SonarTerrain
{
public:
    class Sample
    {
    public:
        glm::vec2 position;
        float distance;     // from its ping's origin
        float strength;     // 0..1, see seabedSonarReturns
        float size;         // world units across
        uint32_t ping;      // the number of its ping
    };
    static constexpr size_t sample_limit = 150000;

    void clear();
    // A later ping has a higher number. Its ring can start while earlier ones still travel.
    void ping(uint32_t number, int32_t seed, const std::vector<float>& features, glm::vec2 origin, float range, int bin_count,
        const std::vector<SeabedObject>& objects);
    // This ping's ring has come this far. Sweep the earlier pings first.
    void sweep(uint32_t number, float to);
    const std::vector<Sample>& getShown() const { return shown; }       // what the rings have passed, oldest first
private:
    class Ping
    {
    public:
        bool reaches(glm::vec2 position, float distance) const;

        uint32_t number;
        glm::vec2 origin;
        float range;
        float bin_size;
        float swept_to = 0.0f;
        std::vector<Sample> samples;        // nearest first
        size_t shown_count = 0;             // the first so many samples are in SonarTerrain::shown
        // What it can reach, on the polar grid its samples came from.
        std::vector<bool> lit;              // bearing by bearing: no shadow there
        std::vector<float> shadow_start;    // per bearing, the distance where a floating contact's shadow starts
    };
    void thinOut(float cell);

    std::vector<Sample> shown;
    std::vector<Ping> travelling;
};

#endif//SONAR_TERRAIN_H
