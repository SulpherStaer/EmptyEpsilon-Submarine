// Self-check for the seabed maths in src/seabed.cpp; needs no engine or GUI.
// Build and run: g++ -std=c++17 -I src src/seabed.cpp submarine/tools/seabed_check.cpp -o /tmp/seabed_check && /tmp/seabed_check
#include "seabed.h"
#include <cstdio>

static int failures = 0;

static void check(bool passed, const char* what)
{
    if (!passed)
    {
        std::printf("FAIL: %s\n", what);
        failures++;
    }
}

int main()
{
    const int32_t seed = 12345;
    std::vector<float> none;
    glm::vec2 probe(-17372.0f, 3100.0f);
    check(seabedHeight(seed, none, probe) == seabedHeight(seed, none, probe), "same seed gives same height");

    bool differs = false;
    for(int n = 0; n < 20; n++)
        differs = differs || seabedHeight(seed, none, glm::vec2(n * 1000.0f, 0.0f)) != seabedHeight(seed + 1, none, glm::vec2(n * 1000.0f, 0.0f));
    check(differs, "another seed gives another seabed");

    bool in_range = true;
    for(int n = -50; n < 50; n++)
    {
        float height = seabedHeight(seed, none, glm::vec2(n * 777.0f, n * -313.0f));
        in_range = in_range && height >= 0.0f && height <= 1.0f;
    }
    check(in_range, "heights stay within 0..1");

    std::vector<float> features;
    glm::vec2 waypoint(2000.0f, 2000.0f);
    seabedAddFeature(features, seabed_channel, 1000.0f, {{0.0f, 0.0f}, waypoint, {4000.0f, 0.0f}});
    float channel = seabedHeight(seed, features, waypoint);
    float around = 0.0f;
    for(int n = 0; n < 8; n++)
        around += seabedHeight(seed, features, waypoint + glm::vec2(n % 2 ? 3000.0f : -3000.0f, n < 4 ? 3000.0f : -3000.0f));
    check(channel == 0.0f, "a channel waypoint is carved to the floor");
    check(channel < around / 8.0f, "a channel waypoint is lower than its surroundings");

    glm::vec2 peak(-9000.0f, 500.0f);
    seabedAddFeature(features, seabed_ridge, 800.0f, {peak});
    check(seabedHeight(seed, features, peak) == 1.0f, "a ridge point is raised to the top");
    check(seabedHeight(seed, features, waypoint) == channel, "a later feature leaves distant ones alone");

    check(seabedHeight(0, none, probe) == 0.0f, "seed 0 is a flat deep floor");

    glm::ivec2 cell(4, 4);
    check(seabedCellHeight(seed, features, cell) == seabedHeight(seed, features, waypoint), "the cache matches the exact height");
    check(seabedCellHeight(seed, none, cell) == seabedHeight(seed, none, waypoint), "the cache rebuilds when features change");

    std::printf(failures ? "seabed check: %d failed\n" : "seabed check: all passed\n", failures);
    return failures ? 1 : 0;
}
