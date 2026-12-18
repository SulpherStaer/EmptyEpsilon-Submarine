// Offline still of one sonar ping on scenario_91_seabed_test.lua's map, beside the top-down truth; no engine or GUI.
// Build: cmake --build <build> --target seabed_render
// Run:   <build>/seabed_render <x> <y> [range] [seed] > still.ppm   (then e.g. convert still.ppm still.png)
//        seed 0 (default) is the test map; any other seed is that random seabed without the test map's shapes.
//        Prints the time the ping's sampling took to stderr.
//        <build>/seabed_render map > map.ppm                  (the truth map alone, 20 km around 0, 0)
// Uses the same seabedSonarReturns() and seabedReturnColor() as the in-game sonar, without its fade and CRT effects.
// Three floating test objects stand in for contacts: a fish, a sea monster and an enemy sub.
#include "seabed.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

static glm::u8vec4 truthColor(float height)
{
    return glm::u8vec4(uint8_t(5.0f + 225.0f * height), uint8_t(25.0f + 190.0f * height), uint8_t(45.0f + 125.0f * height), 255);
}

int main(int argument_count, char** arguments)
{
    bool map_only = argument_count >= 2 && std::string(arguments[1]) == "map";
    if (argument_count < 3 && !map_only)
    {
        std::fprintf(stderr, "usage: seabed_render <x> <y> [range] [seed] > still.ppm, or seabed_render map > map.ppm\n");
        return 1;
    }
    glm::vec2 origin(0.0f, 0.0f);
    float range = 20000.0f;
    int32_t seed = 0;
    if (!map_only)
    {
        origin = glm::vec2(float(std::atof(arguments[1])), float(std::atof(arguments[2])));
        if (argument_count >= 4)
            range = float(std::atof(arguments[3]));
        if (argument_count >= 5)
            seed = int32_t(std::atoi(arguments[4]));
    }

    // shortcut: a copy of scenario_91_seabed_test.lua's shapes; read them from the scenario if more maps need stills.
    std::vector<float> features;
    seabedAddFeature(features, seabed_ridge, 1500.0f, {{-8000.0f, -6000.0f}, {8000.0f, -6000.0f}});
    seabedAddFeature(features, seabed_ridge, 4000.0f, {{9000.0f, 0.0f}});
    seabedAddFeature(features, seabed_ridge, 1500.0f, {{-8000.0f, 5000.0f}, {8000.0f, 5000.0f}});
    seabedAddFeature(features, seabed_ridge, 1500.0f, {{-8000.0f, 10000.0f}, {8000.0f, 10000.0f}});
    seabedAddFeature(features, seabed_ridge, 1200.0f, {{-4000.0f, 0.0f}});
    seabedAddFeature(features, seabed_ridge, 1500.0f, {{-12000.0f, -4000.0f}, {-12000.0f, 4000.0f}});
    seabedAddFeature(features, 0.3f, 250.0f, {{-1250.0f, -11400.0f}, {1000.0f, -11400.0f}, {1250.0f, -11000.0f},
        {1000.0f, -10600.0f}, {-1250.0f, -10600.0f}, {-1250.0f, -11400.0f}});
    seabedAddFeature(features, 0.45f, 300.0f, {{-500.0f, -11000.0f}, {200.0f, -11000.0f}});
    std::vector<SeabedObject> objects = {
        {{-2500.0f, -9000.0f}, 80.0f, 0.45f},   // fish, mid-water
        {{3500.0f, -12500.0f}, 400.0f, 0.5f},   // sea monster, mid-water
        {{-4000.0f, -13000.0f}, 150.0f, seabed_listener_height},  // enemy sub at our depth
    };
    if (seed != 0)
    {
        features = seabedConnections(seed);
        objects.clear();
    }

    const int bearing_count = 720;
    const int bin_count = 160;
    const int size = 800;   // pixels per panel; a panel's radius is the full range
    std::vector<float> echoes;
    if (!map_only)
    {
        auto start = std::chrono::steady_clock::now();
        echoes = seabedSonarReturns(seed, features, origin, range, bearing_count, bin_count, 12345u, objects);
        std::chrono::duration<double, std::milli> took = std::chrono::steady_clock::now() - start;
        std::fprintf(stderr, "ping sampling: %.1f ms\n", took.count());
    }

    int panels = map_only ? 1 : 2;
    float ring_spacing = range >= 10000.0f ? 5000.0f : 1000.0f;
    float pixel = range * 2.0f / float(size);
    std::printf("P6 %d %d 255\n", size * panels, size);
    std::vector<unsigned char> row(size_t(size * panels * 3));
    for(int y = 0; y < size; y++)
    {
        for(int x = 0; x < size; x++)
        {
            glm::vec2 offset((float(x) + 0.5f) / float(size) * 2.0f * range - range, (float(y) + 0.5f) / float(size) * 2.0f * range - range);
            float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);
            bool ring = distance <= range && std::fabs(std::fmod(distance + ring_spacing * 0.5f, ring_spacing) - ring_spacing * 0.5f) < pixel * 0.6f;
            bool center = distance < pixel * 2.5f;

            glm::u8vec4 truth = truthColor(seabedHeight(seed, features, origin + offset));
            for(const SeabedObject& object : objects)
            {
                if (map_only)   // the map shows the scenario's seabed only; the floating objects are still props
                    break;
                glm::vec2 from_object = origin + offset - object.position;
                if (std::sqrt(from_object.x * from_object.x + from_object.y * from_object.y) < std::max(object.radius, pixel * 2.0f))
                    truth = glm::u8vec4(80, 220, 255, 255);
            }
            if (ring)
                truth = glm::u8vec4(70, 130, 170, 255);
            if (center)
                truth = glm::u8vec4(80, 255, 140, 255);
            unsigned char* truth_pixel = &row[size_t(((panels - 1) * size + x) * 3)];
            truth_pixel[0] = truth.r;
            truth_pixel[1] = truth.g;
            truth_pixel[2] = truth.b;
            if (map_only)
                continue;

            glm::u8vec4 color(0, 0, 0, 255);
            if (distance <= range)
            {
                float angle = std::atan2(offset.y, offset.x);
                if (angle < 0.0f)
                    angle += 6.2831853f;
                int bearing = int(angle / 6.2831853f * float(bearing_count) + 0.5f) % bearing_count;
                int bin = std::min(bin_count - 1, std::max(0, int(distance / range * float(bin_count) + 0.5f) - 1));
                color = seabedReturnColor(echoes[size_t(bearing * bin_count + bin)]);
                if (ring)
                    color = glm::u8vec4(std::max<int>(color.r, 70), std::max<int>(color.g, 50), std::max<int>(color.b, 40), 255);
            }
            if (center)
                color = glm::u8vec4(80, 255, 140, 255);
            unsigned char* sonar = &row[size_t(x * 3)];
            sonar[0] = color.r;
            sonar[1] = color.g;
            sonar[2] = color.b;
        }
        std::fwrite(row.data(), 1, row.size(), stdout);
    }
    return 0;
}
