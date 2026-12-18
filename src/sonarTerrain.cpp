#include "sonarTerrain.h"
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <unordered_set>

static constexpr float full_turn = 6.2831853f;
static constexpr float terrain_threshold = 0.02f;   // weaker returns are as dark as the scope, so they are left out

void SonarTerrain::clear()
{
    old.clear();
    latest.clear();
}

// Puts the latest ping's samples with the older ones and keeps the total bounded. A scope can't show two samples in one
// of its own cells, so of samples finer than that (from a shorter range) one per cell stays. With the sweep, the scope
// then draws about one sample per cell. Samples elsewhere on the map count towards sample_limit; past it the oldest go.
void SonarTerrain::storeLatest(float cell)
{
    for(const Sample& sample : latest)
    {
        if (sample.distance > swept_to)
            break;      // a ping that the next one cut short never got there
        old.push_back(sample);
    }
    latest.clear();

    std::unordered_set<uint64_t> taken;
    std::vector<Sample> kept;
    kept.reserve(std::min(old.size(), sample_limit));
    for(auto sample = old.rbegin(); sample != old.rend() && kept.size() < sample_limit; ++sample)
    {
        if (sample->size < cell * 0.9f)
        {
            glm::ivec2 index(glm::floor(sample->position / cell));
            if (!taken.insert(uint64_t(uint32_t(index.x)) << 32 | uint32_t(index.y)).second)
                continue;
            sample->size = cell;
        }
        kept.push_back(*sample);
    }
    std::reverse(kept.begin(), kept.end());
    old = std::move(kept);
}

void SonarTerrain::ping(int32_t seed, const std::vector<float>& features, glm::vec2 ping_origin, float range, int bin_count,
    uint32_t speckle_seed, const std::vector<SeabedObject>& objects)
{
    const int bearing_count = bin_count * 9 / 2;
    origin = ping_origin;
    bin_size = range / float(bin_count);
    storeLatest(bin_size);
    swept_to = 0.0f;

    std::vector<float> returns = seabedSonarReturns(seed, features, origin, range, bearing_count, bin_count, speckle_seed, objects);
    for(int bin = 0; bin < bin_count; bin++)
    {
        float distance = float(bin + 1) * bin_size;
        // Near the ship the rays crowd together; keep every n-th bearing so returns don't pile up there.
        float arc = distance * full_turn / float(bearing_count);
        int stride = std::max(1, int(bin_size / arc));
        for(int bearing = 0; bearing < bearing_count; bearing += stride)
        {
            float strength = returns[size_t(bearing * bin_count + bin)];
            if (strength < terrain_threshold)
                continue;
            float angle = float(bearing) * full_turn / float(bearing_count);
            latest.push_back(Sample{origin + glm::vec2(std::cos(angle), std::sin(angle)) * distance, distance, strength, std::max(bin_size, arc)});
        }
    }

    lit.resize(returns.size());
    for(size_t index = 0; index < returns.size(); index++)
        lit[index] = returns[index] > 0.0f;     // only a shadow returns nothing at all
    // A floating contact's own shadow counts as swept, or older floor would show through it.
    shadow_start.assign(size_t(bearing_count), range * 2.0f);
    for(const SeabedObject& object : objects)
    {
        glm::vec2 offset = object.position - origin;
        float distance = std::max(glm::length(offset), object.radius);
        int half_width = int(std::ceil(std::asin(std::min(object.radius / distance, 1.0f)) / full_turn * float(bearing_count)));
        int middle = int(std::lround(std::atan2(offset.y, offset.x) / full_turn * float(bearing_count)));
        for(int step = -half_width; step <= half_width; step++)
        {
            float& start = shadow_start[size_t(((middle + step) % bearing_count + bearing_count) % bearing_count)];
            start = std::min(start, distance - object.radius);
        }
    }
}

void SonarTerrain::sweep(float from, float to)
{
    swept_to = to;
    old.erase(std::remove_if(old.begin(), old.end(), [this, from, to](const Sample& sample) {
        float distance = glm::length(sample.position - origin);
        return distance > from && distance <= to && reaches(sample.position, distance);
    }), old.end());
}

bool SonarTerrain::reaches(glm::vec2 position, float distance) const
{
    if (lit.empty())
        return false;
    int bearing_count = int(shadow_start.size());
    int bin_count = int(lit.size()) / bearing_count;
    int turned = int(std::lround(std::atan2(position.y - origin.y, position.x - origin.x) / full_turn * float(bearing_count)));
    size_t bearing = size_t((turned % bearing_count + bearing_count) % bearing_count);
    int bin = std::clamp(int(std::lround(distance / bin_size)) - 1, 0, bin_count - 1);
    return lit[bearing * size_t(bin_count) + size_t(bin)] || distance >= shadow_start[bearing];
}
