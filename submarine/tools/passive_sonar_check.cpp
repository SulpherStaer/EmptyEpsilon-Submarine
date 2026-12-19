// Self-check for src/passiveSonar.h. Build: cmake --build <build> --target passive_sonar_check, then run it.
#include "passiveSonar.h"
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

static bool near(float a, float b)
{
    return std::abs(a - b) < 0.01f;
}

int main()
{
    glm::vec2 origin{100.0f, 100.0f};
    check(near(passiveBearing(origin, origin + glm::vec2(0.0f, -10.0f)), 0.0f), "north is 0");
    check(near(passiveBearing(origin, origin + glm::vec2(10.0f, 0.0f)), 90.0f), "east is 90");
    check(near(passiveBearing(origin, origin + glm::vec2(0.0f, 10.0f)), 180.0f), "south is 180");
    check(near(passiveBearing(origin, origin + glm::vec2(-10.0f, 0.0f)), 270.0f), "west is 270");

    check(passiveLoudness(0.0f, 1000.0f) == 0.0f, "a stopped source is silent");
    check(passiveLoudness(60.0f, 1000.0f) > passiveLoudness(20.0f, 1000.0f), "faster is louder");
    check(passiveLoudness(60.0f, 1000.0f) > passiveLoudness(60.0f, 8000.0f), "farther is quieter");
    check(near(passiveLoudness(60.0f, passive_half_distance), 0.5f), "half loudness at the half distance");
    check(passiveNoiseFloor(60.0f) > passiveNoiseFloor(0.0f), "own speed raises the noise floor");

    check(!passiveHeard(passive_silent_speed * 0.95f, 1.0f, 0.0f), "a slow enough source is not heard at any distance");
    check(near(passiveBangReach(passive_loud_bang, 0.0f) / passive_loud_bang, 1.0f), "a stopped listener hears a bang over its whole range");
    check(passiveBangReach(passive_loud_bang, 60.0f) < passive_loud_bang * 0.5f, "a fast listener hears it less than half as far");
    check(passiveBangReach(0.0f, 0.0f) == 0.0f, "no bang, no reach");

    check(passiveEchoReach(0.0f) == 0.0f && passiveEchoReach(passive_silent_speed) == 0.0f, "a silent sub gets no echo of its engine");
    check(passiveEchoReach(30.0f) < passiveEchoReach(60.0f) && passiveEchoReach(120.0f) == passive_echo_range, "a louder engine echoes from farther, up to a limit");

    std::vector<float> row(180, 0.0f);
    passiveAddSource(row, 359.5f, 1.0f, 2.0f);
    check(row[179] > 0.9f, "a source at 359.5 lights the last bin");
    check(row[0] > 0.3f, "and wraps into the first bin");
    check(row[90] == 0.0f, "but not the far side");

    if (failures == 0)
        std::printf("passive_sonar_check: all passed\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
