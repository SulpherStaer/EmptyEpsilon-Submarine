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

static size_t countNear(const std::vector<SonarTerrain::Sample>& samples, glm::vec2 position, float reach)
{
    return size_t(std::count_if(samples.begin(), samples.end(), [=](const SonarTerrain::Sample& sample) {
        return glm::length(sample.position - position) < reach;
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
    terrain.ping(1, features, behind_wall, 1500.0f, bins, 1u, {});
    terrain.sweep(0.0f, 1500.0f);
    terrain.ping(1, features, open_floor, 1500.0f, bins, 2u, {});
    terrain.sweep(0.0f, 1500.0f);
    check(countNear(terrain.getOld(), behind_wall, 1000.0f) > 100, "a ping elsewhere leaves the first picture alone");

    terrain.ping(1, features, {0.0f, 0.0f}, 9000.0f, bins, 3u, {});
    size_t hidden = countNear(terrain.getOld(), behind_wall, 1000.0f);
    size_t open = countNear(terrain.getOld(), open_floor, 1000.0f);
    check(hidden > 100 && open > 100, "old samples stay while the ring has not come by");
    terrain.sweep(0.0f, 2000.0f);
    check(countNear(terrain.getOld(), open_floor, 1000.0f) == open, "the ring only sweeps what it passed");
    terrain.sweep(2000.0f, 9000.0f);
    check(countNear(terrain.getOld(), behind_wall, 1000.0f) > hidden / 2, "rock keeps old samples behind it from the sweep");
    check(countNear(terrain.getOld(), open_floor, 1000.0f) < open / 4, "the ring sweeps old samples in the open");

    size_t most = 0;
    for(int n = 0; n < 60; n++)
    {
        const float ranges[] = {2000.0f, 6000.0f, 18000.0f};
        terrain.ping(1, features, {float(n % 8) * 5000.0f, float(n / 8) * 5000.0f}, ranges[n % 3], bins, uint32_t(n), {});
        terrain.sweep(0.0f, ranges[n % 3]);
        most = std::max(most, terrain.getOld().size() + terrain.getLatest().size());
    }
    std::printf("most samples held over 60 pings: %d (latest ping %d)\n", int(most), int(terrain.getLatest().size()));
    check(terrain.getOld().size() <= SonarTerrain::sample_limit, "the store stays within its limit");

    if (failures == 0)
        std::printf("sonar_terrain_check: all passed\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
