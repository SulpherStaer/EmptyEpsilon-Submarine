// Self-check for the seabed maths in src/seabed.cpp; needs no engine or GUI.
// Build and run: g++ -std=c++17 -I src src/seabed.cpp submarine/tools/seabed_check.cpp -o /tmp/seabed_check && /tmp/seabed_check
// With a file name it also writes a seabed picture there, to open in an image viewer.
#include "seabed.h"
#include <algorithm>
#include <chrono>
#include <cmath>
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

// How many samples of water within seabed_map_reach can't be reached from the largest piece of it.
static int cutOffWater(int32_t seed, const std::vector<float>& features, float spacing)
{
    const int side = int(seabed_map_reach * 2.0f / spacing) + 1;
    std::vector<bool> water;
    for(int cell = 0; cell < side * side; cell++)
        water.push_back(seabedHeight(seed, features, glm::vec2(float(cell % side), float(cell / side)) * spacing - seabed_map_reach, false) < seabed_listener_height);
    size_t total = 0;
    size_t largest = 0;
    for(int start = 0; start < side * side; start++)
    {
        std::vector<int> piece;
        auto visit = [&](int cell) {
            if (!water[size_t(cell)])
                return;
            water[size_t(cell)] = false;
            piece.push_back(cell);
        };
        visit(start);
        for(size_t index = 0; index < piece.size(); index++)
        {
            int cell = piece[index];
            if (cell % side > 0)
                visit(cell - 1);
            if (cell % side < side - 1)
                visit(cell + 1);
            if (cell >= side)
                visit(cell - side);
            if (cell < side * (side - 1))
                visit(cell + side);
        }
        total += piece.size();
        largest = std::max(largest, piece.size());
    }
    return int(total - largest);
}

// Generated seabeds: all water in one piece, rock left as cover, and a way out for what starts inside rock.
static void checkConnections()
{
    const std::vector<float> none;
    for(int32_t seed : {1, 2, 42, 12345, 777777, 31337, 987654321, 2000000000})
    {
        auto start = std::chrono::steady_clock::now();
        std::vector<float> channels = seabedConnections(seed);
        double milliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        // Twice as fine as the sampling that placed the channels. The few spots it may still find are dips in a rock's
        // top narrower than a sub is long.
        int before = cutOffWater(seed, none, 62.5f);
        int after = cutOffWater(seed, channels, 62.5f);
        int rock = 0;
        int rescued = 0;
        for(int step = 0; step < 2000; step++)
        {
            glm::vec2 point(float(step % 50) * 2300.0f - 57000.0f, float(step / 50) * 2900.0f - 57000.0f);
            if (seabedHeight(seed, channels, point, false) < seabed_listener_height)
                continue;
            rock++;
            glm::vec2 open = seabedNearestWater(seed, channels, point, 70.0f);
            rescued += seabedHeight(seed, channels, open, false) < seabed_listener_height ? 1 : 0;
        }
        std::printf("seed %d: %d channels in %.0f ms, cut-off water %d -> %d samples, %.0f%% rock\n", seed, int(channels.size() / 7),
            milliseconds, before, after, rock / 20.0);
        check(before > 1000 && after <= 20, "a generated seabed's water is all connected");
        check(rock > 100, "a generated seabed keeps rock as cover");
        check(rescued == rock, "everything that starts in rock finds open water");
        check(channels == seabedConnections(seed), "the same seed gives the same channels");
    }
    check(seabedConnections(0).empty(), "a flat seabed needs no channels");
    glm::vec2 open_water(1234.0f, 567.0f);
    check(seabedNearestWater(0, none, open_water, 70.0f) == open_water, "what is in open water stays where it is");
}

static void checkWallAt()
{
    std::vector<float> features;
    seabedAddFeature(features, seabed_channel, 1000.0f, {{0.0f, 0.0f}, {5000.0f, 0.0f}});
    size_t wall = features.size();
    seabedAddFeature(features, seabed_ridge, 600.0f, {{0.0f, 3000.0f}, {2000.0f, 3000.0f}, {2000.0f, 5000.0f}});
    size_t on_top = features.size();
    seabedAddFeature(features, 0.4f, 600.0f, {{2000.0f, 3000.0f}});
    check(seabedWallAt(features, glm::vec2(1000.0f, 3200.0f), 0.0f) == wall, "a point on a wall finds that wall");
    check(seabedWallAt(features, glm::vec2(2000.0f, 3000.0f), 0.0f) == on_top, "where walls overlap, the last one is found");
    check(seabedWallAt(features, glm::vec2(1000.0f, 3600.0f), 0.0f) == features.size(), "a point beside a wall finds nothing");
    check(seabedWallAt(features, glm::vec2(1000.0f, 3600.0f), 300.0f) == wall, "unless the margin reaches the wall");
    check(seabedWallAt(features, glm::vec2(1000.0f, 0.0f), 0.0f) == features.size(), "a channel is no wall");
    check(seabedFeatureEnd(features, on_top) == features.size() && seabedFeatureEnd(features, features.size()) == features.size(),
        "the last feature ends the list");
}

// A seabed drawn as a picture and read back keeps its water and rock.
static void checkImage(const char* png_path)
{
    const int32_t seed = 42;
    const int side = 800;
    std::vector<float> features = seabedConnections(seed);
    seabedAddFeature(features, seabed_ridge, 600.0f, {{-20000.0f, -20000.0f}, {10000.0f, -5000.0f}});
    std::vector<uint8_t> picture = seabedDrawImage(seed, features, side);
    std::vector<uint32_t> packed = seabedPackImage(picture, side, side, seabed_map_reach * 2.0f);
    check(packed.size() * 4 < 200000, "a packed picture stays light");
    int32_t image_seed = seabedUseImage(packed);
    check(image_seed < 0, "a picture gets a seed of its own");
    const std::vector<float> none;
    int same = 0;
    const int points = 10000;
    for(int step = 0; step < points; step++)
    {
        glm::vec2 point(float(step % 100) * 1200.0f - 59400.0f, float(step / 100) * 1200.0f - 59400.0f);
        bool drawn = seabedHeight(seed, features, point, false) >= seabed_listener_height;
        same += (seabedHeight(image_seed, none, point, false) >= seabed_listener_height) == drawn ? 1 : 0;
    }
    std::printf("seabed picture: %d of %d points keep being rock or water\n", same, points);
    check(same > points * 98 / 100, "a seabed survives being saved and opened as a picture");
    bool wall_holds = true;
    for(int step = 0; step <= 100; step++)
        wall_holds = wall_holds && seabedHeight(image_seed, none, glm::vec2(-20000.0f + 300.0f * float(step), -20000.0f + 150.0f * float(step)), false) >= seabed_listener_height;
    check(wall_holds, "a drawn wall has no gaps in the picture");

    // Two pixels side by side, black and white, over 1000 units: deep on the left, rock on the right.
    int32_t two = seabedUseImage(seabedPackImage({0, 255}, 2, 1, 1000.0f));
    check(seabedHeight(two, none, glm::vec2(-400.0f, 0.0f), false) == 0.0f && seabedHeight(two, none, glm::vec2(400.0f, 0.0f), false) == 1.0f,
        "black is deep and white is rock");
    check(seabedUseImage({}) == 0 && seabedUseImage({1u, 100u, 100u, 1000u, 0u}) == 0, "a broken picture is refused");

    if (png_path)
    {
        std::vector<uint8_t> png = seabedEncodePng(picture, side, side);
        std::FILE* output = std::fopen(png_path, "wb");
        check(output && std::fwrite(png.data(), 1, png.size(), output) == png.size(), "the picture can be written");
        if (output)
            std::fclose(output);
    }
}

int main(int argument_count, char** arguments)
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

    // Boulders: within 300 m (two boulder cells) of some point there is a bump of 5 m or more over 10 m steps.
    float biggest_step = 0.0f;
    for(int n = 0; n < 30000; n++)
    {
        glm::vec2 point(float(n % 300) * 10.0f, float(n / 300) * 10.0f);
        biggest_step = std::max(biggest_step, std::abs(seabedHeight(seed, none, point + glm::vec2(10.0f, 0.0f)) - seabedHeight(seed, none, point)));
    }
    check(biggest_step * seabed_relief > 5.0f, "a random seabed has small-scale relief (boulders)");

    glm::ivec2 cell(4, 4);
    check(seabedCellHeight(seed, features, cell) == seabedHeight(seed, features, waypoint), "the cache matches the exact height");
    check(seabedCellHeight(seed, none, cell) == seabedHeight(seed, none, waypoint), "the cache rebuilds when features change");

    // Sonar returns, on scenario 91's seamount: a flat floor (seed 0) with a round hill at 9000, 0.
    std::vector<float> seamount;
    seabedAddFeature(seamount, seabed_ridge, 4000.0f, {{9000.0f, 0.0f}});
    const int bins = 160;
    const float range = 20000.0f;
    // The sub 4.5 km from the hill's centre, just short of its foot (its slope starts 4 km out).
    std::vector<float> echoes = seabedSonarReturns(0, seamount, glm::vec2(4500.0f, 0.0f), range, 720, bins, 7u);
    auto binAt = [&](float distance) { return int(distance / range * float(bins)) - 1; };
    float floor_in_front = 0.0f;
    for(int bin = binAt(250.0f); bin <= binAt(500.0f); bin++)
        floor_in_front = std::max(floor_in_front, echoes[size_t(bin)]);
    float face = 0.0f;   // bearing 0 points east, straight at the hill; its face reaches sub depth about 1.8 km out
    for(int bin = binAt(1250.0f); bin <= binAt(2250.0f); bin++)
        face = std::max(face, echoes[size_t(bin)]);
    check(face > floor_in_front * 2.0f && face > 0.5f, "the seamount's face at sub depth returns stronger than the floor in front");

    std::vector<float> flat = seabedSonarReturns(0, none, glm::vec2(0.0f, 0.0f), range, 720, bins, 7u);
    float floor_at_1km = 0.0f;
    for(int bearing = 0; bearing < 720; bearing++)
        floor_at_1km = std::max(floor_at_1km, flat[size_t(bearing * bins + binAt(1000.0f))]);
    check(floor_at_1km < 0.25f, "flat floor 1 km away stays faint");

    // A low wall (0.3, below the sub) 3 km east: a short shadow behind it, then lit floor again.
    std::vector<float> low_wall;
    seabedAddFeature(low_wall, 0.3f, 250.0f, {{3000.0f, -3000.0f}, {3000.0f, 3000.0f}});
    std::vector<float> behind_wall = seabedSonarReturns(0, low_wall, glm::vec2(0.0f, 0.0f), range, 720, bins, 7u);
    check(behind_wall[size_t(binAt(3750.0f))] == 0.0f && behind_wall[size_t(binAt(4250.0f))] == 0.0f, "a low ridge casts a shadow");
    check(behind_wall[size_t(binAt(5000.0f))] > 0.0f && behind_wall[size_t(binAt(8000.0f))] > 0.0f, "the floor is lit again behind a low ridge");

    // A fish 3 km east at mid-water: its echo, lit floor just behind it, then its shadow further out, then floor again.
    std::vector<SeabedObject> fish = {{{3000.0f, 0.0f}, 100.0f, 0.45f}};
    std::vector<float> around_fish = seabedSonarReturns(0, none, glm::vec2(0.0f, 0.0f), range, 720, bins, 7u, fish);
    check(around_fish[size_t(binAt(3000.0f))] > 0.5f, "a floating object echoes");
    check(around_fish[size_t(binAt(4000.0f))] > 0.0f, "the floor just behind a floating object is lit (a gap)");
    check(around_fish[size_t(binAt(6000.0f))] == 0.0f, "a floating object's shadow falls further behind it");
    check(around_fish[size_t(binAt(9000.0f))] > 0.0f, "the floor beyond that shadow is lit");

    // The same object as a flat disc (a fin): its shadow is shorter than the round one's.
    auto shadowLength = [&](const std::vector<float>& returns) {
        int shadowed = 0;
        for(int bin = binAt(3500.0f); bin < bins; bin++)
            shadowed += returns[size_t(bin)] == 0.0f ? 1 : 0;
        return shadowed;
    };
    std::vector<SeabedObject> fin = {{{3000.0f, 0.0f}, 100.0f, 0.45f, true, 15.0f}};
    std::vector<float> around_fin = seabedSonarReturns(0, none, glm::vec2(0.0f, 0.0f), range, 720, bins, 7u, fin);
    check(shadowLength(around_fin) > 0, "a flat disc casts a shadow");
    check(shadowLength(around_fin) < shadowLength(around_fish) / 2, "a flat disc's shadow is shorter than a round one's");

    // Cost: a long-range ping as the Sonar station takes it (200 bins, 900 bearings) with five creatures
    // of about 100 shape discs each. Printed, not checked; it runs once per ping.
    std::vector<SeabedObject> crowd;
    for(int creature = 0; creature < 5; creature++)
        for(int disc = 0; disc < 100; disc++)
            crowd.push_back(SeabedObject{{2000.0f + 3000.0f * float(creature) + float(disc % 10) * 40.0f, float(disc / 10) * 40.0f}, 50.0f, 0.2f, false, 20.0f});
    auto start = std::chrono::steady_clock::now();
    std::vector<float> crowd_returns = seabedSonarReturns(0, none, glm::vec2(0.0f, 0.0f), 18000.0f, 900, 200, 7u, crowd);
    double milliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    std::printf("long-range ping with 5 x 100 shape discs: %.1f ms\n", milliseconds);
    check(crowd_returns.size() == size_t(900 * 200), "a crowded ping returns every sample");

    // Contacts behind rock: a full wall hides a mid-water contact, a low wreck does not, open water never does.
    const float contact_top = seabed_listener_height * seabed_relief;   // contacts are at the sub's depth
    std::vector<float> wall;
    seabedAddFeature(wall, seabed_ridge, 800.0f, {{3000.0f, -2000.0f}, {3000.0f, 2000.0f}});
    std::vector<float> wreck;
    seabedAddFeature(wreck, 0.3f, 800.0f, {{3000.0f, -2000.0f}, {3000.0f, 2000.0f}});
    check(seabedLineOfSight(0, none, glm::vec2(0.0f, 0.0f), glm::vec2(6000.0f, 0.0f), contact_top, 400.0f), "open water: a contact is in sight");
    check(!seabedLineOfSight(0, wall, glm::vec2(0.0f, 0.0f), glm::vec2(6000.0f, 0.0f), contact_top, 400.0f), "a wall hides the contact behind it");
    check(seabedLineOfSight(0, wall, glm::vec2(0.0f, 0.0f), glm::vec2(2000.0f, 0.0f), contact_top, 400.0f), "a contact in front of a wall is in sight");
    check(seabedLineOfSight(0, wall, glm::vec2(0.0f, 0.0f), glm::vec2(2900.0f, 0.0f), contact_top, 400.0f), "a contact sitting in the edge of a wall still echoes");
    check(seabedLineOfSight(0, wreck, glm::vec2(0.0f, 0.0f), glm::vec2(6000.0f, 0.0f), contact_top, 400.0f), "a low wreck does not hide a contact");

    // Chart contours: a straight ridge has one wall line on each side, where the rock reaches the sub's depth.
    std::vector<float> ridge;
    seabedAddFeature(ridge, seabed_ridge, 800.0f, {{0.0f, -9000.0f}, {0.0f, 9000.0f}});
    std::vector<glm::vec2> chart = seabedContour(0, ridge, glm::vec2(-1250.0f, -1250.0f), 125.0f, 20, seabed_listener_height);
    check(chart.size() == 80, "a straight ridge gives two chart lines of 20 cells");
    bool on_wall = true;
    for(glm::vec2 point : chart)
        on_wall = on_wall && std::abs(seabedHeight(0, ridge, point) - seabed_listener_height) < 0.05f;
    check(on_wall, "chart lines run where the rock reaches the sub's depth");
    check(seabedContour(0, wreck, glm::vec2(2000.0f, -1000.0f), 125.0f, 20, seabed_listener_height).empty(), "a low wreck is no wall");
    float most_boulder = 0.0f;
    for(int step = 0; step < 4000; step++)
    {
        glm::vec2 point(float(step) * 37.0f, float(step) * 11.0f);
        most_boulder = std::max(most_boulder, seabedHeight(42, none, point) - seabedHeight(42, none, point, false));
    }
    check(most_boulder > 0.005f, "the chart height leaves boulders out");

    checkConnections();
    checkWallAt();
    checkImage(argument_count > 1 ? arguments[1] : nullptr);

    std::printf(failures ? "seabed check: %d failed\n" : "seabed check: all passed\n", failures);
    return failures ? 1 : 0;
}
