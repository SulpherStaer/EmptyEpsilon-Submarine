#include "seabed.h"
#include <glm/geometric.hpp>
#include <algorithm>
#include <cmath>
#include <unordered_map>

static float latticeValue(uint32_t seed, int32_t x, int32_t y)
{
    uint32_t hash = seed * 747796405u + uint32_t(x) * 2891336453u + uint32_t(y) * 3266489917u;
    hash ^= hash >> 16;
    hash *= 2246822519u;
    hash ^= hash >> 13;
    hash *= 3266489917u;
    hash ^= hash >> 16;
    return float(hash & 0xFFFF) / 65535.0f;
}

static float smoothstep(float edge0, float edge1, float value)
{
    float t = std::clamp((value - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Smoothly interpolated lattice values; `feature_size` is the lattice spacing in world units.
static float valueNoise(uint32_t seed, glm::vec2 position, float feature_size)
{
    glm::vec2 scaled = position / feature_size;
    float floor_x = std::floor(scaled.x);
    float floor_y = std::floor(scaled.y);
    int32_t x = int32_t(floor_x);
    int32_t y = int32_t(floor_y);
    float blend_x = smoothstep(0.0f, 1.0f, scaled.x - floor_x);
    float blend_y = smoothstep(0.0f, 1.0f, scaled.y - floor_y);
    float top = latticeValue(seed, x, y) + (latticeValue(seed, x + 1, y) - latticeValue(seed, x, y)) * blend_x;
    float bottom = latticeValue(seed, x, y + 1) + (latticeValue(seed, x + 1, y + 1) - latticeValue(seed, x, y + 1)) * blend_x;
    return top + (bottom - top) * blend_y;
}

static float distanceToSegment(glm::vec2 position, glm::vec2 start, glm::vec2 end)
{
    glm::vec2 segment = end - start;
    float length_squared = glm::dot(segment, segment);
    float along = length_squared > 0.0f ? std::clamp(glm::dot(position - start, segment) / length_squared, 0.0f, 1.0f) : 0.0f;
    return glm::length(position - (start + segment * along));
}

void seabedAddFeature(std::vector<float>& features, float kind, float width, const std::vector<glm::vec2>& points)
{
    features.push_back(kind);
    features.push_back(width);
    features.push_back(float(points.size()));
    for(glm::vec2 point : points)
    {
        features.push_back(point.x);
        features.push_back(point.y);
    }
}

float seabedHeight(int32_t seed, const std::vector<float>& features, glm::vec2 position)
{
    // Seed 0 is a flat deep floor, so a test map shows only its own channels and ridges.
    float height = 0.0f;
    if (seed != 0)
    {
        uint32_t base = uint32_t(seed);
        height = valueNoise(base, position, 6000.0f) * 0.55f
            + valueNoise(base + 1u, position, 2500.0f) * 0.3f
            + valueNoise(base + 2u, position, 900.0f) * 0.15f;
        // Value noise bunches up around 0.5; stretch it so there are real deeps and shallows.
        height = std::clamp((height - 0.5f) * 2.2f + 0.5f, 0.0f, 1.0f);
    }

    // Features in list order: each pulls the height towards its floor or ceiling, fully within half its width.
    size_t index = 0;
    while(index + 3 <= features.size())
    {
        float target = features[index];
        float width = features[index + 1];
        size_t point_count = size_t(features[index + 2]);
        index += 3;
        if (point_count == 0 || index + point_count * 2 > features.size())
            break;
        float distance = glm::length(position - glm::vec2(features[index], features[index + 1]));
        for(size_t point = 1; point < point_count; point++)
        {
            glm::vec2 start(features[index + point * 2 - 2], features[index + point * 2 - 1]);
            glm::vec2 end(features[index + point * 2], features[index + point * 2 + 1]);
            distance = std::min(distance, distanceToSegment(position, start, end));
        }
        index += point_count * 2;
        float strength = 1.0f - smoothstep(width * 0.5f, width, distance);
        height += (target - height) * strength;
    }
    return height;
}

float seabedCellHeight(int32_t seed, const std::vector<float>& features, glm::ivec2 cell)
{
    // shortcut: cells are memoised as the ships explore and never evicted; fine for one scenario's map.
    static int32_t cached_seed = 0;
    static std::vector<float> cached_features;
    static std::unordered_map<int64_t, float> cache;
    if (seed != cached_seed || features != cached_features)
    {
        cache.clear();
        cached_seed = seed;
        cached_features = features;
    }
    int64_t key = int64_t(uint64_t(uint32_t(cell.x)) << 32 | uint64_t(uint32_t(cell.y)));
    auto found = cache.find(key);
    if (found != cache.end())
        return found->second;
    float height = seabedHeight(seed, features, glm::vec2(cell) * seabed_cell_size);
    cache.emplace(key, height);
    return height;
}
