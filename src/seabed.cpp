#include "seabed.h"
#include <glm/geometric.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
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

// Small relief for short-range sonar, in seabed heights: rubble patches and sparse boulders 30-150 m across.
// Boulders sit on a grid with at most one per cell, so a point only needs its own and the 8 neighbouring cells.
static float seabedDetail(uint32_t seed, glm::vec2 position)
{
    const float boulder_spacing = 160.0f;   // world units; wider than the largest boulder, so 3x3 cells cover it
    float patch = smoothstep(0.45f, 0.75f, valueNoise(seed + 3u, position, 1500.0f));
    float detail = valueNoise(seed + 4u, position, 45.0f) * 0.012f * patch;
    int32_t cell_x = int32_t(std::floor(position.x / boulder_spacing));
    int32_t cell_y = int32_t(std::floor(position.y / boulder_spacing));
    for(int32_t y = cell_y - 1; y <= cell_y + 1; y++)
    {
        for(int32_t x = cell_x - 1; x <= cell_x + 1; x++)
        {
            // Sparse on bare sediment, denser in rubble patches.
            if (latticeValue(seed + 5u, x, y) > 0.1f + 0.25f * patch)
                continue;
            glm::vec2 centre = glm::vec2(float(x) + latticeValue(seed + 6u, x, y), float(y) + latticeValue(seed + 7u, x, y)) * boulder_spacing;
            float size = latticeValue(seed + 8u, x, y);
            float radius = 15.0f + 60.0f * size * size;     // mostly small
            float distance = glm::length(position - centre);
            if (distance < radius)
            {
                // A steep-sided dome about 0.8 of its radius tall: bright face towards the sub, a shadow behind.
                float dome = std::sqrt(1.0f - (distance / radius) * (distance / radius)) * radius * 0.8f / seabed_relief;
                detail = std::max(detail, dome);
            }
        }
    }
    return detail;
}

float seabedHeight(int32_t seed, const std::vector<float>& features, glm::vec2 position, bool boulders)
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
        // Before the features, so channels and ridges keep their exact shape.
        if (boulders)
            height = std::min(height + seabedDetail(base, position), 1.0f);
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

std::vector<glm::vec2> seabedContour(int32_t seed, const std::vector<float>& features, glm::vec2 corner, float cell_size,
    int cells, float level)
{
    const int side = cells + 1;
    std::vector<float> heights(size_t(side * side));
    for(int y = 0; y < side; y++)
        for(int x = 0; x < side; x++)
            heights[size_t(y * side + x)] = seabedHeight(seed, features, corner + glm::vec2(float(x), float(y)) * cell_size, false);

    // Marching squares: the line crosses a cell edge where one end is above the level and the other is not.
    static const glm::ivec2 corners[5] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}, {0, 0}};
    std::vector<glm::vec2> lines;
    for(int y = 0; y < cells; y++)
    {
        for(int x = 0; x < cells; x++)
        {
            // Two crossings make one line, four (a saddle) make two, so the points always come in pairs.
            for(int edge = 0; edge < 4; edge++)
            {
                glm::ivec2 from = glm::ivec2(x, y) + corners[edge];
                glm::ivec2 to = glm::ivec2(x, y) + corners[edge + 1];
                float a = heights[size_t(from.y * side + from.x)];
                float b = heights[size_t(to.y * side + to.x)];
                if ((a >= level) != (b >= level))
                    lines.push_back(corner + (glm::vec2(from) + glm::vec2(to - from) * ((level - a) / (b - a))) * cell_size);
            }
        }
    }
    return lines;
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

glm::u8vec4 seabedReturnColor(float strength, ESonarPalette palette)
{
    static const float palettes[3][5][4] = {
        {{0.0f, 8, 2, 2}, {0.3f, 120, 12, 0}, {0.6f, 230, 80, 0}, {0.85f, 255, 190, 20}, {1.0f, 255, 255, 190}},    // amber
        {{0.0f, 8, 1, 1}, {0.3f, 110, 4, 6}, {0.6f, 215, 24, 24}, {0.85f, 255, 90, 80}, {1.0f, 255, 225, 215}},     // red
        {{0.0f, 2, 8, 5}, {0.3f, 4, 70, 40}, {0.6f, 30, 160, 90}, {0.85f, 130, 225, 150}, {1.0f, 225, 255, 225}},   // sea-green
    };
    const auto& stops = palettes[int(palette)];
    strength = std::clamp(strength, 0.0f, 1.0f);
    int index = 0;
    while(index < 3 && strength > stops[index + 1][0])
        index++;
    float blend = (strength - stops[index][0]) / (stops[index + 1][0] - stops[index][0]);
    auto channel = [&](int component) { return uint8_t(stops[index][component] + (stops[index + 1][component] - stops[index][component]) * blend); };
    return glm::u8vec4(channel(1), channel(2), channel(3), 255);
}

bool seabedLineOfSight(int32_t seed, const std::vector<float>& features, glm::vec2 origin, glm::vec2 target, float top_height,
    float clearance, bool boulders)
{
    const float listener = seabed_listener_height * seabed_relief;
    glm::vec2 offset = target - origin;
    float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);
    // 100 m steps, like a Short-range ping's samples; capped so a Long-range check stays cheap.
    int steps = std::min(std::max(int(distance / 100.0f), 1), 200);
    float target_slope = (top_height - listener) / std::max(distance, 1.0f);
    for(int step = 1; step < steps; step++)
    {
        float along = float(step) / float(steps);
        if (distance * (1.0f - along) < clearance)
            break;
        float rock = seabedHeight(seed, features, origin + offset * along, boulders) * seabed_relief;
        if ((rock - listener) / (distance * along) > target_slope)
            return false;
    }
    return true;
}

// The features a ray could touch, in the same order; the rest wouldn't change any height along it. Keeps a ping on a
// map with many rocks cheap.
static std::vector<float> featuresNearRay(const std::vector<float>& features, glm::vec2 origin, glm::vec2 direction, float range)
{
    std::vector<float> near_ray;
    for(size_t index = 0; index + 3 <= features.size();)
    {
        size_t end = index + 3 + size_t(features[index + 2]) * 2;
        if (end == index + 3 || end > features.size())
            break;
        // A circle around the first waypoint that holds the whole feature.
        glm::vec2 first(features[index + 3], features[index + 4]);
        float reach = 0.0f;
        for(size_t point = index + 5; point < end; point += 2)
            reach = std::max(reach, glm::length(glm::vec2(features[point], features[point + 1]) - first));
        reach += features[index + 1];
        glm::vec2 offset = first - origin;
        float along = glm::dot(offset, direction);
        if (along > -reach && along < range + reach && std::abs(offset.x * direction.y - offset.y * direction.x) < reach)
            near_ray.insert(near_ray.end(), features.begin() + std::ptrdiff_t(index), features.begin() + std::ptrdiff_t(end));
        index = end;
    }
    return near_ray;
}

std::vector<float> seabedSonarReturns(int32_t seed, const std::vector<float>& features, glm::vec2 origin, float range,
    int bearing_count, int bin_count, uint32_t speckle_seed, const std::vector<SeabedObject>& objects)
{
    const float listener = seabed_listener_height * seabed_relief;
    std::vector<float> returns(size_t(bearing_count * bin_count), 0.0f);
    float bin_size = range / float(bin_count);

    // An object the ray passes: where along the ray, how high, and the half size of its slice (a sphere's chord).
    class Crossing
    {
    public:
        float distance;
        float height;
        float half_size;    // along the ray
        float half_height;  // up and down
        bool echoes;
    };
    std::vector<Crossing> crossings;

    for(int bearing = 0; bearing < bearing_count; bearing++)
    {
        float angle = float(bearing) * 6.2831853f / float(bearing_count);
        glm::vec2 direction(std::cos(angle), std::sin(angle));
        crossings.clear();
        for(const SeabedObject& object : objects)
        {
            glm::vec2 offset = object.position - origin;
            float along = glm::dot(offset, direction);
            float aside = std::abs(offset.x * direction.y - offset.y * direction.x);
            if (along > 0.0f && aside < object.radius)
            {
                float chord = std::sqrt(object.radius * object.radius - aside * aside);
                // An ellipsoid: its slice is as much flatter than a sphere's as the object is.
                float half_height = object.half_height < 0.0f ? chord : chord * object.half_height / object.radius;
                crossings.push_back(Crossing{along, object.height * seabed_relief, chord, half_height, object.echoes});
            }
        }

        const std::vector<float> near_ray = featuresNearRay(features, origin, direction, range);
        float horizon = -1.0e9f;
        // Exact heights per sample, not the 500 m cache: small shapes like a wreck would smear away.
        float previous_height = seabedHeight(seed, near_ray, origin);
        for(int bin = 0; bin < bin_count; bin++)
        {
            float distance = float(bin + 1) * bin_size;
            float height = seabedHeight(seed, near_ray, origin + direction * distance);
            float rise = (height - previous_height) * seabed_relief / bin_size;
            previous_height = height;
            uint32_t sample = uint32_t(bearing) * 4099u + uint32_t(bin);
            float grain = latticeValue(speckle_seed, int32_t(sample), 1);
            float falloff = 1.0f - 0.35f * distance / range;

            // A floating object echoes from the bins it fills, if the terrain does not hide it.
            bool object_echo = false;
            for(const Crossing& crossing : crossings)
            {
                if (crossing.echoes && std::abs(distance - crossing.distance) <= std::max(crossing.half_size, bin_size * 0.5f)
                    && (crossing.height + crossing.half_height - listener) / distance >= horizon)
                    object_echo = true;
            }
            if (object_echo)
            {
                returns[size_t(bearing * bin_count + bin)] = (0.75f + 0.25f * grain) * falloff;
                continue;
            }

            // Viewshed: a point below the steepest sight line so far is in acoustic shadow.
            float sight = (height * seabed_relief - listener) / distance;
            if (sight < horizon)
                continue;
            horizon = sight;
            // A nearer floating object in the sight line hides it too. Sound passes under and over it,
            // so its shadow on the floor starts some way behind the object.
            bool hidden = false;
            for(const Crossing& crossing : crossings)
            {
                float line_height = listener + (height * seabed_relief - listener) * crossing.distance / distance;
                if (crossing.distance < distance && std::abs(line_height - crossing.height) < crossing.half_height)
                    hidden = true;
            }
            if (hidden)
                continue;

            float level = std::min(height / seabed_listener_height, 1.0f);
            float facing = std::clamp(rise * 0.5f, 0.0f, 1.0f);
            float rock = (level * level * 0.85f + facing * 0.5f) * (0.6f + 0.8f * grain);
            // Lit floor is a dark speckled field, so shadows read as holes in it.
            float floor_grain = latticeValue(speckle_seed, int32_t(sample), 2);
            float floor = 0.04f + 0.18f * floor_grain * floor_grain;
            returns[size_t(bearing * bin_count + bin)] = std::min(std::max(rock, floor) * falloff, 1.0f);
        }
    }
    return returns;
}
