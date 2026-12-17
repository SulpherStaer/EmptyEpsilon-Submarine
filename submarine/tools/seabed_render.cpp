// Offline still of one sonar ping on scenario_91_seabed_test.lua's map, beside the top-down truth; no engine or GUI.
// Build: cmake --build <build> --target seabed_render
// Run:   <build>/seabed_render <x> <y> > still.ppm   (then e.g. convert still.ppm still.png)
// Uses the same seabedSonarReturns() and seabedReturnColor() as the in-game sonar, without its fade and CRT effects.
#include "seabed.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

int main(int argument_count, char** arguments)
{
    if (argument_count < 3)
    {
        std::fprintf(stderr, "usage: seabed_render <x> <y> > still.ppm\n");
        return 1;
    }
    glm::vec2 origin(float(std::atof(arguments[1])), float(std::atof(arguments[2])));

    // shortcut: a copy of scenario_91_seabed_test.lua's shapes; read them from the scenario if more maps need stills.
    std::vector<float> features;
    seabedAddFeature(features, seabed_ridge, 1500.0f, {{-8000.0f, -6000.0f}, {8000.0f, -6000.0f}});
    seabedAddFeature(features, seabed_ridge, 4000.0f, {{9000.0f, 0.0f}});
    seabedAddFeature(features, seabed_ridge, 1500.0f, {{-8000.0f, 5000.0f}, {8000.0f, 5000.0f}});
    seabedAddFeature(features, seabed_ridge, 1500.0f, {{-8000.0f, 10000.0f}, {8000.0f, 10000.0f}});
    seabedAddFeature(features, seabed_ridge, 1200.0f, {{-4000.0f, 0.0f}});
    seabedAddFeature(features, seabed_ridge, 1500.0f, {{-12000.0f, -4000.0f}, {-12000.0f, 4000.0f}});

    const float range = 20000.0f;
    const int bearing_count = 720;
    const int bin_count = 160;
    const int size = 800;   // pixels per panel; the sonar panel's radius is the full range
    std::vector<float> echoes = seabedSonarReturns(0, features, origin, range, bearing_count, bin_count, 12345u);

    std::printf("P6 %d %d 255\n", size * 2, size);
    std::vector<unsigned char> row(size_t(size * 2 * 3));
    for(int y = 0; y < size; y++)
    {
        for(int x = 0; x < size; x++)
        {
            glm::vec2 offset((float(x) + 0.5f) / float(size) * 2.0f * range - range, (float(y) + 0.5f) / float(size) * 2.0f * range - range);
            float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);
            bool ring = std::fabs(std::fmod(distance + 2500.0f, 5000.0f) - 2500.0f) < 30.0f;   // every 5 km
            unsigned char* sonar = &row[size_t(x * 3)];
            unsigned char* truth = &row[size_t((size + x) * 3)];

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
            sonar[0] = color.r;
            sonar[1] = color.g;
            sonar[2] = color.b;

            float height = seabedHeight(0, features, origin + offset);
            truth[0] = (unsigned char)(5.0f + 225.0f * height);
            truth[1] = (unsigned char)(25.0f + 190.0f * height);
            truth[2] = (unsigned char)(45.0f + 125.0f * height);
            if (ring && distance <= range)
            {
                truth[0] = 70;
                truth[1] = 130;
                truth[2] = 170;
            }
            if (distance < 120.0f)  // the sub
            {
                sonar[0] = truth[0] = 80;
                sonar[1] = truth[1] = 255;
                sonar[2] = truth[2] = 140;
            }
        }
        std::fwrite(row.data(), 1, row.size(), stdout);
    }
    return 0;
}
