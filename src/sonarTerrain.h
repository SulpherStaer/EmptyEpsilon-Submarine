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
    };
    static constexpr size_t sample_limit = 150000;

    void clear();
    void ping(int32_t seed, const std::vector<float>& features, glm::vec2 origin, float range, int bin_count,
        uint32_t speckle_seed, const std::vector<SeabedObject>& objects);
    // The latest ping's ring went from one distance to the next.
    void sweep(float from, float to);
    const std::vector<Sample>& getOld() const { return old; }           // of earlier pings
    const std::vector<Sample>& getLatest() const { return latest; }     // nearest first; a sample shows once the ring reaches it
private:
    void storeLatest(float cell);
    bool reaches(glm::vec2 position, float distance) const;

    std::vector<Sample> old;        // oldest first
    std::vector<Sample> latest;
    // What the latest ping can reach, on the polar grid its samples came from.
    glm::vec2 origin{0.0f, 0.0f};
    float bin_size = 0.0f;
    float swept_to = 0.0f;
    std::vector<bool> lit;              // bearing by bearing: no shadow there
    std::vector<float> shadow_start;    // per bearing, the distance where a floating contact's shadow starts
};

#endif//SONAR_TERRAIN_H
