#ifndef SONAR_PASSIVE_H
#define SONAR_PASSIVE_H

#include "graphics/renderTarget.h"
#include <unordered_map>
#include <vector>

// Passive sonar drawn inside the scope: a slow sweep listens round the compass and paints a bearing strobe wherever
// something makes noise. Bearing only, no range: a strobe spans the whole radius. Strobes fade slowly, so a moving
// contact leaves a fan that shows its bearing drift. Computed on each client from replicated positions and velocities;
// another ship's ping flashes a bright strobe at its bearing.
class SonarPassiveLayer
{
public:
    void draw(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    // Volume bars just outside the scope's rim, 'length' pixels at full loudness: loudness per bearing right now,
    // nothing about distance.
    void drawRimBars(sp::RenderTarget& renderer, glm::vec2 center, float radius, float length);
private:
    void listenForPings(float now);
    void sweep(float from, float to, float now);

    std::vector<float> signal;          // per bearing bin: loudness, decaying slowly
    std::vector<float> signal_time;     // when each bin's signal was last set
    std::vector<float> noise;           // per bearing bin: background noise heard on the last sweep
    std::vector<float> noise_time;
    class Flash
    {
    public:
        float bearing;
        float time;
    };
    std::vector<Flash> flashes;
    std::unordered_map<int32_t, int32_t> ping_counts;   // last seen ping counter per ship, by multiplayer id
    float sweep_angle = 0.0f;           // degrees, true bearing
    float last_time = -1.0f;
    uint32_t sweep_count = 0;
};

#endif//SONAR_PASSIVE_H
