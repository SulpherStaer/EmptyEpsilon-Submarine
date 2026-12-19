#include "sonarTerrain.h"
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <limits>

static constexpr float full_turn = 6.2831853f;
static constexpr float terrain_threshold = 0.02f;   // weaker returns are as dark as the scope, so they are left out
static constexpr float finer = 0.9f;                // a layer with bins smaller than this part of a ping's is finer than it
static constexpr float same_floor = 0.25f;          // strength that a fine and a coarse picture of the same floor may differ
static constexpr float half_diagonal = 0.71f;       // of a square sample, as a part of its size
static constexpr float covered = 0.75f;             // the part of a coarse cell that finer samples have to fill to replace it

void SonarTerrain::clear()
{
    shown.clear();
    travelling.clear();
}

void SonarTerrain::ping(uint32_t number, int32_t seed, const std::vector<float>& features, glm::vec2 origin, float range, int bin_count,
    const std::vector<SeabedObject>& objects, float share)
{
    Ping ping;
    ping.share = share;
    ping.number = number;
    ping.origin = origin;
    ping.range = range;
    ping.bin_size = range / float(bin_count);
    ping.bin_count = bin_count;
    ping.bearing_count = bin_count * 9 / 2;
    ping.returns = seabedSonarReturns(seed, features, origin, range, ping.bearing_count, bin_count, number, objects);

    ping.shadow_start.assign(size_t(ping.bearing_count), range * 2.0f);
    for(const SeabedObject& object : objects)
    {
        glm::vec2 offset = object.position - origin;
        float distance = std::max(glm::length(offset), object.radius);
        int half_width = int(std::ceil(std::asin(std::min(object.radius / distance, 1.0f)) / full_turn * float(ping.bearing_count)));
        int middle = int(std::lround(std::atan2(offset.y, offset.x) / full_turn * float(ping.bearing_count)));
        for(int step = -half_width; step <= half_width; step++)
        {
            float& start = ping.shadow_start[size_t(((middle + step) % ping.bearing_count + ping.bearing_count) % ping.bearing_count)];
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
    const bool done = to >= ping->range;
    const int end = done ? ping->bin_count : std::min(int(to / ping->bin_size), ping->bin_count);
    if (end > ping->swept_bins)
        sweepBins(*ping, ping->swept_bins, end);
    ping->swept_bins = end;
    if (done)
    {
        travelling.erase(ping);
        dropOldest();
    }
}

void SonarTerrain::sweepBins(const Ping& ping, int first, int end)
{
    // What finer samples show in each of the cells, to hold against what this ping finds there.
    class Finer
    {
    public:
        float area = 0.0f;
        float level = 0.0f;
        int count = 0;
    };
    std::vector<Finer> finer_cells(size_t((end - first) * ping.bearing_count));
    auto finerAt = [&](int bearing, int bin) -> Finer& { return finer_cells[size_t((bin - first) * ping.bearing_count + bearing)]; };
    auto isFiner = [&ping](float bin_size) { return bin_size < ping.bin_size * finer; };
    int bearing, bin;
    for(const auto& layer : shown)
    {
        if (!isFiner(layer.first))
            continue;
        for(const Sample& sample : layer.second)
        {
            if (sample.ping > ping.number || !ping.cellAt(sample.position, first, end, bearing, bin))
                continue;
            Finer& cell = finerAt(bearing, bin);
            cell.area += sample.size * sample.size;
            cell.level += sample.strength;
            cell.count++;
        }
    }
    auto finerHolds = [&](int at_bearing, int at_bin) {
        const Finer& cell = finerAt(at_bearing, at_bin);
        return cell.count > 0 && ping.at(at_bearing, at_bin) > 0.0f
            && std::abs(cell.level / float(cell.count) - ping.level(at_bearing, at_bin)) < same_floor;
    };

    for(auto& layer : shown)
    {
        const bool is_finer = isFiner(layer.first);
        const bool is_coarser = layer.first * finer > ping.bin_size;
        std::vector<Sample>& samples = layer.second;
        samples.erase(std::remove_if(samples.begin(), samples.end(), [&](const Sample& sample) {
            // A coarse sample that sticks out past this ping's range stays below it, or a ring of gaps shows there.
            return sample.ping < ping.number && ping.cellAt(sample.position, first, end, bearing, bin) && ping.reaches(bearing, bin)
                && !(is_finer && finerHolds(bearing, bin))
                && !(is_coarser && glm::length(sample.position - ping.origin) + sample.size * half_diagonal > ping.range);
        }), samples.end());
    }

    std::vector<Sample>& samples = shown[ping.bin_size];
    for(bin = first; bin < end; bin++)
    {
        const float distance = float(bin + 1) * ping.bin_size;
        const float arc = distance * full_turn / float(ping.bearing_count);
        const float size = std::max(ping.bin_size, arc);
        const int stride = ping.stride(bin);
        for(bearing = 0; bearing < ping.bearing_count; bearing += stride)
        {
            const float strength = ping.at(bearing, bin);
            if (strength < terrain_threshold || !ping.renews(bearing, bin) || (finerAt(bearing, bin).area > size * size * covered && finerHolds(bearing, bin)))
                continue;
            float angle = float(bearing) * full_turn / float(ping.bearing_count);
            samples.push_back(Sample{ping.origin + glm::vec2(std::cos(angle), std::sin(angle)) * distance, strength, size, ping.number,
                bearing / stride, bin});
        }
    }
}

// Samples elsewhere on the map count towards the limit; past it, the oldest pings go.
void SonarTerrain::dropOldest()
{
    while(true)
    {
        size_t count = 0;
        uint32_t oldest = std::numeric_limits<uint32_t>::max();
        for(const auto& layer : shown)
        {
            count += layer.second.size();
            for(const Sample& sample : layer.second)
                oldest = std::min(oldest, sample.ping);
        }
        if (count <= sample_limit)
            return;
        for(auto& layer : shown)
        {
            layer.second.erase(std::remove_if(layer.second.begin(), layer.second.end(),
                [oldest](const Sample& sample) { return sample.ping == oldest; }), layer.second.end());
        }
    }
}

// Near the ship the rays crowd together; only every n-th bearing counts, so returns don't pile up there.
int SonarTerrain::Ping::stride(int bin) const
{
    return std::max(1, int(float(bearing_count) / (float(bin + 1) * full_turn)));
}

bool SonarTerrain::Ping::renews(int bearing, int bin) const
{
    if (share >= 1.0f)
        return true;
    const float part = float(bin) / float(bin_count);
    return seabedNoise(number, bearing, bin) < share * (1.0f - part * part);
}

bool SonarTerrain::Ping::cellAt(glm::vec2 position, int first, int end, int& bearing, int& bin) const
{
    const glm::vec2 offset = position - origin;
    bin = std::max(int(std::lround(glm::length(offset) / bin_size)) - 1, 0);
    if (bin < first || bin >= end)
        return false;
    const int step = stride(bin);
    const int cells = (bearing_count + step - 1) / step;
    const int cell = int(std::lround(std::atan2(offset.y, offset.x) / full_turn * float(bearing_count) / float(step)));
    bearing = (cell % cells + cells) % cells * step;
    return true;
}

float SonarTerrain::Ping::level(int bearing, int bin) const
{
    const int step = stride(bin);
    float total = 0.0f;
    int count = 0;
    for(int near_bin = std::max(bin - 1, 0); near_bin <= std::min(bin + 1, bin_count - 1); near_bin++)
    {
        for(int turn = -1; turn <= 1; turn++)
        {
            const float strength = at(((bearing + turn * step) % bearing_count + bearing_count) % bearing_count, near_bin);
            if (strength <= 0.0f)
                continue;
            total += strength;
            count++;
        }
    }
    return count > 0 ? total / float(count) : 0.0f;
}
