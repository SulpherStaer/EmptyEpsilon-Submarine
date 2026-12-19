#ifndef SONAR_TERRAIN_H
#define SONAR_TERRAIN_H

#include "seabed.h"
#include <cstddef>
#include <functional>
#include <map>

// The seabed picture a sonar scope has built up over its pings. It never fades: a sample stays until a newer ping's
// ring sweeps its spot, in range and with no rock between. A ping on a longer range is coarser. It leaves finer samples
// alone as long as it finds about the same there. GUI-free so submarine/tools/sonar_terrain_check.cpp can test it.
class SonarTerrain
{
public:
    class Sample
    {
    public:
        glm::vec2 position;
        float distance;     // from its ping's origin
        float strength;     // 0..1, see seabedSonarReturns
        float falloff;      // the part of the strength that distance left, see seabedFalloff
        float size;         // world units across
        uint32_t ping;      // the number of its ping
    };
    typedef std::map<float, std::vector<Sample>, std::greater<float>> Layers;  // by the bin size of the ping, coarsest first
    static constexpr size_t sample_limit = 300000;

    void clear();
    // A later ping has a higher number. Its ring can start while earlier ones still travel.
    void ping(uint32_t number, int32_t seed, const std::vector<float>& features, glm::vec2 origin, float range, int bin_count,
        const std::vector<SeabedObject>& objects);
    // This ping's ring has come this far. Sweep the earlier pings first.
    void sweep(uint32_t number, float to);
    const Layers& getShown() const { return shown; }        // what the rings have passed
private:
    class Ping
    {
    public:
        int stride(int bin) const;
        // The grid cell a point is in. False outside the bins from first up to end.
        bool cellAt(glm::vec2 position, int first, int end, int& bearing, int& bin) const;
        float at(int bearing, int bin) const { return returns[size_t(bearing * bin_count + bin)]; }
        // Lit floor, or the shadow of a floating contact; older floor would show through that.
        bool reaches(int bearing, int bin) const { return at(bearing, bin) > 0.0f || float(bin + 1) * bin_size >= shadow_start[size_t(bearing)]; }
        // The strength around a cell without its falloff, averaged over the speckle.
        float level(int bearing, int bin) const;

        uint32_t number;
        glm::vec2 origin;
        float range;
        float bin_size;
        int bin_count;
        int bearing_count;
        int swept_bins = 0;
        std::vector<float> returns;         // see seabedSonarReturns
        std::vector<float> shadow_start;    // per bearing, the distance where a floating contact's shadow starts
    };
    void sweepBins(const Ping& ping, int first, int end);
    void dropOldest();

    Layers shown;
    std::vector<Ping> travelling;
};

#endif//SONAR_TERRAIN_H
