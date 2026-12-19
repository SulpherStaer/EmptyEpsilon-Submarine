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

static size_t countNear(const SonarTerrain& terrain, uint32_t ping, glm::vec2 position, float reach)
{
    size_t count = 0;
    for(const auto& layer : terrain.getShown())
    {
        count += size_t(std::count_if(layer.second.begin(), layer.second.end(), [=](const SonarTerrain::Sample& sample) {
            return sample.ping == ping && glm::length(sample.position - position) < reach;
        }));
    }
    return count;
}

static size_t countAll(const SonarTerrain& terrain)
{
    size_t count = 0;
    for(const auto& layer : terrain.getShown())
        count += layer.second.size();
    return count;
}

int main()
{
    const int bins = 150;
    std::vector<float> features;
    seabedAddFeature(features, seabed_ridge, 1200.0f, {{4000.0f, -3000.0f}, {4000.0f, 3000.0f}});
    const glm::vec2 behind_wall(6500.0f, 0.0f);
    const glm::vec2 open_floor(-4000.0f, 0.0f);

    SonarTerrain terrain;
    terrain.ping(1u, 1, features, behind_wall, 9000.0f, bins, {});
    terrain.sweep(1u, 9000.0f);
    terrain.ping(2u, 1, features, open_floor, 9000.0f, bins, {});
    terrain.sweep(2u, 1500.0f);
    check(countNear(terrain, 1u, behind_wall, 1000.0f) > 100, "a ping elsewhere leaves the first picture alone");

    terrain.ping(3u, 1, features, {0.0f, 0.0f}, 9000.0f, bins, {});
    size_t hidden = countNear(terrain, 1u, behind_wall, 1000.0f);
    size_t open = countNear(terrain, 2u, open_floor, 1000.0f);
    check(hidden > 100 && open > 100, "old samples stay while the ring has not come by");
    terrain.sweep(3u, 2000.0f);
    check(countNear(terrain, 2u, open_floor, 1000.0f) == open, "the ring only sweeps what it passed");
    terrain.sweep(3u, 9000.0f);
    check(countNear(terrain, 1u, behind_wall, 1000.0f) > hidden / 2, "rock keeps old samples behind it from the sweep");
    check(countNear(terrain, 2u, open_floor, 1000.0f) < open / 4, "the ring sweeps old samples in the open");

    // Two rings at once: the second starts before the first is done, and both finish.
    SonarTerrain twice;
    auto countOf = [&twice](uint32_t ping) { return countNear(twice, ping, {0.0f, 0.0f}, 9000.0f); };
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

    // Layers: a long, coarse ping after a short, fine one.
    const glm::vec2 wall_side(850.0f, 0.0f);
    std::vector<float> wall;
    seabedAddFeature(wall, seabed_ridge, 300.0f, {{900.0f, -1500.0f}, {900.0f, 1500.0f}});
    for(bool wall_gone : {false, true})
    {
        SonarTerrain layers;
        layers.ping(1u, 1, wall, {0.0f, 0.0f}, 2000.0f, bins, {});
        layers.sweep(1u, 2000.0f);
        const size_t fine = countNear(layers, 1u, {0.0f, 0.0f}, 2000.0f);
        const size_t fine_wall = countNear(layers, 1u, wall_side, 200.0f);
        layers.ping(2u, 1, wall_gone ? std::vector<float>() : wall, {0.0f, 0.0f}, 18000.0f, bins, {});
        layers.sweep(2u, 18000.0f);
        check(fine_wall > 100, "the fine ping shows the wall");
        if (wall_gone)
        {
            check(countNear(layers, 1u, wall_side, 200.0f) < fine_wall / 10, "a coarse ping wipes a fine picture of what is gone");
            check(countNear(layers, 2u, wall_side, 200.0f) > 0, "the coarse ping shows what is there now");
        }else{
            check(countNear(layers, 1u, {0.0f, 0.0f}, 2000.0f) > fine * 9 / 10, "a coarse ping leaves a fine picture of the same floor");
            check(countNear(layers, 2u, {0.0f, 0.0f}, 600.0f) < 10, "coarse samples stay out of a fine picture");
            check(countNear(layers, 2u, {-5000.0f, 0.0f}, 1000.0f) > 100, "the coarse ping fills the floor around the fine picture");
            layers.ping(3u, 1, wall, {0.0f, 0.0f}, 2000.0f, bins, {});
            layers.sweep(3u, 2000.0f);
            check(countNear(layers, 1u, {0.0f, 0.0f}, 600.0f) == 0, "a ping on the same range replaces the picture");
        }
        check(layers.getShown().begin()->first > layers.getShown().rbegin()->first, "the coarsest layer comes first");
    }

    size_t most = 0;
    for(int n = 0; n < 60; n++)
    {
        const float ranges[] = {2000.0f, 6000.0f, 18000.0f};
        const uint32_t number = uint32_t(n) + 4u;
        terrain.ping(number, 1, features, {float(n % 8) * 5000.0f, float(n / 8) * 5000.0f}, ranges[n % 3], bins, {});
        terrain.sweep(number, ranges[n % 3]);
        check(countAll(terrain) <= SonarTerrain::sample_limit, "a finished ping leaves the store within its limit");
        most = std::max(most, countAll(terrain));
    }
    std::printf("most samples held over 60 pings: %d\n", int(most));

    if (failures == 0)
        std::printf("sonar_terrain_check: all passed\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
