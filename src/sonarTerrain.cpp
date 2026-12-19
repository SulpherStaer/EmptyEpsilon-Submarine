#include "sonarTerrain.h"
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <unordered_set>

static constexpr float full_turn = 6.2831853f;
static constexpr float terrain_threshold = 0.02f;   // weaker returns are as dark as the scope, so they are left out

void SonarTerrain::clear()
{
    shown.clear();
    travelling.clear();
}

// Keeps the number of samples bounded. A scope can't show two samples in one
// of its own cells, so of samples finer than that (from a shorter range) one per cell stays. With the sweep, the scope
// then draws about one sample per cell. Samples elsewhere on the map count towards sample_limit; past it the oldest go.
void SonarTerrain::thinOut(float cell)
{
    std::unordered_set<uint64_t> taken;
    std::vector<Sample> kept;
    kept.reserve(std::min(shown.size(), sample_limit));
    for(auto sample = shown.rbegin(); sample != shown.rend() && kept.size() < sample_limit; ++sample)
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
    shown = std::move(kept);
}

void SonarTerrain::ping(uint32_t number, int32_t seed, const std::vector<float>& features, glm::vec2 origin, float range, int bin_count,
    const std::vector<SeabedObject>& objects)
{
    const int bearing_count = bin_count * 9 / 2;
    const float bin_size = range / float(bin_count);
    thinOut(bin_size);
    Ping ping;
    ping.number = number;
    ping.origin = origin;
    ping.range = range;
    ping.bin_size = bin_size;

    std::vector<float> returns = seabedSonarReturns(seed, features, origin, range, bearing_count, bin_count, number, objects);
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
            ping.samples.push_back(Sample{origin + glm::vec2(std::cos(angle), std::sin(angle)) * distance, distance, strength, std::max(bin_size, arc), number});
        }
    }

    ping.lit.resize(returns.size());
    for(size_t index = 0; index < returns.size(); index++)
        ping.lit[index] = returns[index] > 0.0f;     // only a shadow returns nothing at all
    // A floating contact's own shadow counts as swept, or older floor would show through it.
    ping.shadow_start.assign(size_t(bearing_count), range * 2.0f);
    for(const SeabedObject& object : objects)
    {
        glm::vec2 offset = object.position - origin;
        float distance = std::max(glm::length(offset), object.radius);
        int half_width = int(std::ceil(std::asin(std::min(object.radius / distance, 1.0f)) / full_turn * float(bearing_count)));
        int middle = int(std::lround(std::atan2(offset.y, offset.x) / full_turn * float(bearing_count)));
        for(int step = -half_width; step <= half_width; step++)
        {
            float& start = ping.shadow_start[size_t(((middle + step) % bearing_count + bearing_count) % bearing_count)];
            start = std::min(start, distance - object.radius);
        }
    }
    travelling.push_back(std::move(ping));
}

void SonarTerrain::sweep(uint32_t number, float to)
{
    auto ping = std::find_if(travelling.begin(), travelling.end(), [number](const Ping& other) { return other.number == number; });
    if (ping == travelling.end())
        return;
    shown.erase(std::remove_if(shown.begin(), shown.end(), [&ping, to](const Sample& sample) {
        if (sample.ping >= ping->number)
            return false;
        float distance = glm::length(sample.position - ping->origin);
        return distance > ping->swept_to && distance <= to && ping->reaches(sample.position, distance);
    }), shown.end());
    const bool done = to >= ping->range;
    while(ping->shown_count < ping->samples.size() && (done || ping->samples[ping->shown_count].distance <= to))
        shown.push_back(ping->samples[ping->shown_count++]);
    ping->swept_to = to;
    if (done)
        travelling.erase(ping);
}

bool SonarTerrain::Ping::reaches(glm::vec2 position, float distance) const
{
    int bearing_count = int(shadow_start.size());
    int bin_count = int(lit.size()) / bearing_count;
    int turned = int(std::lround(std::atan2(position.y - origin.y, position.x - origin.x) / full_turn * float(bearing_count)));
    size_t bearing = size_t((turned % bearing_count + bearing_count) % bearing_count);
    int bin = std::clamp(int(std::lround(distance / bin_size)) - 1, 0, bin_count - 1);
    return lit[bearing * size_t(bin_count) + size_t(bin)] || distance >= shadow_start[bearing];
}
