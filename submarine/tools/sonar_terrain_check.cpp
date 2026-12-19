// Self-check for src/sonarTerrain.h. Build: cmake --build <build> --target sonar_terrain_check, then run it.
#include "sonarTerrain.h"
#include <glm/glm.hpp>
#include <algorithm>
#include <cstdio>
#include <cstdlib>

static int failures = 0;

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAIL: %s\n", what);
        failures++;
    }
}

// Samples of the first two pings.
static size_t countNear(const std::vector<SonarTerrain::Sample>& samples, glm::vec2 position, float reach)
{
    return size_t(std::count_if(samples.begin(), samples.end(), [=](const SonarTerrain::Sample& sample) {
        return sample.ping <= 2u && glm::length(sample.position - position) < reach;
    }));
}

int main()
{
    const int bins = 150;
    std::vector<float> features;
    seabedAddFeature(features, seabed_ridge, 1200.0f, {{4000.0f, -3000.0f}, {4000.0f, 3000.0f}});
    const glm::vec2 behind_wall(6500.0f, 0.0f);
    const glm::vec2 open_floor(-4000.0f, 0.0f);

    SonarTerrain terrain;
    terrain.ping(1u, 1, features, behind_wall, 1500.0f, bins, {});
    terrain.sweep(1u, 1500.0f);
    terrain.ping(2u, 1, features, open_floor, 1500.0f, bins, {});
    terrain.sweep(2u, 1500.0f);
    check(countNear(terrain.getShown(), behind_wall, 1000.0f) > 100, "a ping elsewhere leaves the first picture alone");

    terrain.ping(3u, 1, features, {0.0f, 0.0f}, 9000.0f, bins, {});
    size_t hidden = countNear(terrain.getShown(), behind_wall, 1000.0f);
    size_t open = countNear(terrain.getShown(), open_floor, 1000.0f);
    check(hidden > 100 && open > 100, "old samples stay while the ring has not come by");
    terrain.sweep(3u, 2000.0f);
    check(countNear(terrain.getShown(), open_floor, 1000.0f) == open, "the ring only sweeps what it passed");
    terrain.sweep(3u, 9000.0f);
    check(countNear(terrain.getShown(), behind_wall, 1000.0f) > hidden / 2, "rock keeps old samples behind it from the sweep");
    check(countNear(terrain.getShown(), open_floor, 1000.0f) < open / 4, "the ring sweeps old samples in the open");

    // Two rings at once: the second starts before the first is done, and both finish.
    SonarTerrain twice;
    auto countOf = [&twice](uint32_t ping) {
        return std::count_if(twice.getShown().begin(), twice.getShown().end(), [ping](const SonarTerrain::Sample& sample) { return sample.ping == ping; });
    };
    twice.ping(1u, 1, {}, {0.0f, 0.0f}, 6000.0f, bins, {});
    twice.sweep(1u, 3000.0f);
    const auto half_way = countOf(1u);
    twice.ping(2u, 1, {}, {0.0f, 0.0f}, 6000.0f, bins, {});
    twice.sweep(1u, 6000.0f);
    check(countOf(1u) > half_way, "a new ping lets the ring before it travel on");
    twice.sweep(2u, 2000.0f);
    check(countOf(1u) > 0 && countOf(2u) > 0, "the second ring only replaces what it passed");
    twice.sweep(2u, 6000.0f);
    check(countOf(2u) > half_way && countOf(1u) < half_way / 10, "the second ring replaces the first one's picture");

    size_t most = 0;
    for(int n = 0; n < 60; n++)
    {
        const float ranges[] = {2000.0f, 6000.0f, 18000.0f};
        const uint32_t number = uint32_t(n) + 4u;
        terrain.ping(number, 1, features, {float(n % 8) * 5000.0f, float(n / 8) * 5000.0f}, ranges[n % 3], bins, {});
        check(terrain.getShown().size() <= SonarTerrain::sample_limit, "a ping brings the store back within its limit");
        terrain.sweep(number, ranges[n % 3]);
        most = std::max(most, terrain.getShown().size());
    }
    std::printf("most samples held over 60 pings: %d\n", int(most));

    if (failures == 0)
        std::printf("sonar_terrain_check: all passed\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
