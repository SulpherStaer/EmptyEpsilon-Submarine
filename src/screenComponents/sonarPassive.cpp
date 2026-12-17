#include "sonarPassive.h"
#include "main.h"
#include "playerInfo.h"
#include "passiveSonar.h"
#include "random.h"
#include "vectorUtils.h"
#include "spaceObjects/playerSpaceship.h"
#include <algorithm>

static constexpr int bearing_bins = 360;
static constexpr float sweep_period = 5.0f;         // seconds per turn; the active ping ring is much faster
static constexpr float trace_width = 2.0f;          // degrees, the angular fuzz of one noise source
static constexpr float ping_flash_time = 1.5f;      // seconds a heard ping flashes its whole strobe
static constexpr float inner_radius = 0.06f;        // strobes start just off the centre, as a fraction of the radius
static constexpr float draw_threshold = 0.03f;

// Cooler, dimmer amber than the active returns, so passive bearings read as a separate layer underneath.
static const glm::u8vec4 strobe_color{255, 185, 90, 255};
static const glm::u8vec4 sweep_color{255, 210, 140, 255};
// Rim level meter: bright bars on a dark track, so the loudness reads at a glance.
static const glm::u8vec4 meter_bar{255, 220, 140, 255};
static const glm::u8vec4 meter_track{20, 10, 4, 230};
static const glm::u8vec4 meter_edge{255, 185, 90, 110};

static float hash(uint32_t seed, uint32_t index)
{
    uint32_t value = seed * 747796405u + index * 2891336453u;
    value ^= value >> 16;
    value *= 2246822519u;
    value ^= value >> 13;
    return float(value & 0xFFFF) / 65535.0f;
}

static glm::u8vec4 withAlpha(glm::u8vec4 color, float alpha)
{
    return glm::u8vec4(color.r, color.g, color.b, uint8_t(255.0f * std::clamp(alpha, 0.0f, 1.0f)));
}

void SonarPassiveLayer::draw(sp::RenderTarget& renderer, glm::vec2 center, float radius)
{
    if (!my_spaceship)
        return;
    float now = engine->getElapsedTime();
    if (signal.empty())
    {
        signal.assign(bearing_bins, 0.0f);
        noise.assign(bearing_bins, 0.0f);
        noise_seed.assign(bearing_bins, 0u);
    }
    listenForPings(now);
    if (last_time >= 0.0f)
    {
        // Cap the step after a hitch, so one long frame does not sweep more than a turn.
        float step = std::min(now - last_time, sweep_period) * 360.0f / sweep_period;
        sweep(sweep_angle, sweep_angle + step);
        sweep_angle = std::fmod(sweep_angle + step, 360.0f);
    }
    last_time = now;

    // No fading: each bearing shows what the last sweep heard there until the sweep passes it again.
    float bin_width = 360.0f / float(bearing_bins);
    for(int bin = 0; bin < bearing_bins; bin++)
    {
        float level = signal[size_t(bin)];
        if (level < draw_threshold)
            continue;
        // A wedge from near the centre to the edge, brighter towards the edge: bearing, but no range.
        glm::vec2 left = vec2FromAngle(float(bin) * bin_width - 90.0f);
        glm::vec2 right = vec2FromAngle(float(bin + 1) * bin_width - 90.0f);
        float middle = (inner_radius + 1.0f) * 0.5f * radius;
        float inner = inner_radius * radius;
        renderer.drawTriangleStrip({center + left * inner, center + right * inner, center + left * middle, center + right * middle},
            withAlpha(strobe_color, level * 0.35f));
        renderer.drawTriangleStrip({center + left * middle, center + right * middle, center + left * radius, center + right * radius},
            withAlpha(strobe_color, level * 0.7f));
    }

    // Background noise: a few faint dots per bearing, more when the own ship is loud.
    for(int bin = 0; bin < bearing_bins; bin++)
    {
        float level = noise[size_t(bin)];
        int dots = int(level * 10.0f);
        for(int dot = 0; dot < dots; dot++)
        {
            uint32_t seed = noise_seed[size_t(bin)];
            float distance = (inner_radius + (1.0f - inner_radius) * hash(seed, uint32_t(dot) * 2u)) * radius;
            float bearing = (float(bin) + hash(seed, uint32_t(dot) * 2u + 1u)) * bin_width;
            glm::vec2 position = center + vec2FromAngle(bearing - 90.0f) * distance;
            renderer.fillRect(sp::Rect(position.x - 1.0f, position.y - 1.0f, 2.0f, 2.0f), withAlpha(strobe_color, 0.25f + level * 0.3f));
        }
    }

    flashes.erase(std::remove_if(flashes.begin(), flashes.end(), [now](const Flash& flash) {
        return now - flash.time > ping_flash_time;
    }), flashes.end());
    for(const Flash& flash : flashes)
    {
        float fade = 1.0f - (now - flash.time) / ping_flash_time;
        glm::vec2 direction = vec2FromAngle(flash.bearing - 90.0f);
        glm::vec2 side = glm::vec2(-direction.y, direction.x) * 3.0f;
        glm::vec2 inner = center + direction * (inner_radius * radius);
        glm::vec2 outer = center + direction * radius;
        renderer.drawTriangleStrip({inner - side, inner + side, outer - side * 2.0f, outer + side * 2.0f}, withAlpha(sweep_color, fade * 0.5f));
        renderer.drawLine(inner, outer, glm::u8vec4(255, 245, 220, uint8_t(240.0f * fade)));
    }

    // The sweep line with a short fading trail, slower and thinner than the active ping ring.
    for(int trail = 0; trail < 8; trail++)
    {
        glm::vec2 front = vec2FromAngle(sweep_angle - float(trail) * 2.0f - 90.0f);
        glm::vec2 back = vec2FromAngle(sweep_angle - float(trail + 1) * 2.0f - 90.0f);
        renderer.drawTriangleStrip({center, center, center + front * radius, center + back * radius},
            withAlpha(sweep_color, 0.12f * (1.0f - float(trail) / 8.0f)));
    }
    glm::vec2 direction = vec2FromAngle(sweep_angle - 90.0f);
    renderer.drawLine(center + direction * (inner_radius * radius), center + direction * radius, withAlpha(sweep_color, 0.6f));
}

void SonarPassiveLayer::drawRimBars(sp::RenderTarget& renderer, glm::vec2 center, float radius, float length)
{
    if (!my_spaceship)
        return;
    float now = engine->getElapsedTime();
    glm::vec2 origin = my_spaceship->getPosition();
    std::vector<float> row(bearing_bins, 0.0f);
    foreach(SpaceObject, obj, space_object_list)
    {
        if (obj == my_spaceship)
            continue;
        float level = passiveLoudness(glm::length(obj->getVelocity()), glm::length(obj->getPosition() - origin));
        if (level > 0.01f)
            passiveAddSource(row, passiveBearing(origin, obj->getPosition()), level, trace_width);
    }
    for(const Flash& flash : flashes)
        passiveAddSource(row, flash.bearing, 1.5f * (1.0f - (now - flash.time) / ping_flash_time), trace_width * 0.5f);
    // Live, unlike the strobes (Sil's choice): the current loudness, minus what the own noise drowns out.
    float drowned = passiveNoiseFloor(glm::length(my_spaceship->getVelocity())) * 0.5f;

    float bin_width = 360.0f / float(bearing_bins);
    float base = radius + 3.0f;
    // The meter's track: a dark band with thin edges, so even a short bar reads as a level against it.
    renderer.drawCircleOutline(center, base + length, length, meter_track);
    renderer.drawCircleOutline(center, base + 1.0f, 1.0f, meter_edge);
    renderer.drawCircleOutline(center, base + length, 1.0f, meter_edge);
    for(int bin = 0; bin < bearing_bins; bin++)
    {
        float level = std::min(row[size_t(bin)] - drowned, 1.0f);
        if (level < draw_threshold)
            continue;
        glm::vec2 left = vec2FromAngle(float(bin) * bin_width - 90.0f);
        glm::vec2 right = vec2FromAngle(float(bin + 1) * bin_width - 90.0f);
        // Square root, so quiet contacts still get a readable bar; louder is always taller.
        float top = base + std::max(std::sqrt(level) * length, 4.0f);
        renderer.drawTriangleStrip({center + left * base, center + right * base, center + left * top, center + right * top},
            withAlpha(meter_bar, 0.75f + 0.25f * level));
        renderer.drawLine(center + left * top, center + right * top, glm::u8vec4(255, 250, 225, 255));
    }
}

void SonarPassiveLayer::listenForPings(float now)
{
    glm::vec2 origin = my_spaceship->getPosition();
    foreach(SpaceObject, obj, space_object_list)
    {
        P<SpaceShip> ship = obj;
        if (!ship || obj == my_spaceship)
            continue;
        auto known = ping_counts.find(obj->getMultiplayerId());
        int32_t count = ship->getSonarPingCount();
        // The first sighting only syncs the counter, so opening the station does not replay old pings.
        if (known != ping_counts.end() && known->second != count)
        {
            float bearing = passiveBearing(origin, obj->getPosition());
            flashes.push_back(Flash{bearing, now});
            std::vector<float> row(bearing_bins, 0.0f);
            passiveAddSource(row, bearing, 1.5f, trace_width * 0.5f);
            for(int bin = 0; bin < bearing_bins; bin++)
            {
                signal[size_t(bin)] = std::max(signal[size_t(bin)], row[size_t(bin)]);
            }
        }
        ping_counts[obj->getMultiplayerId()] = count;
    }
}

void SonarPassiveLayer::sweep(float from, float to)
{
    float bin_width = 360.0f / float(bearing_bins);
    int first = int(std::floor(from / bin_width));
    int last = int(std::floor(to / bin_width));
    if (first == last)
        return;

    // What every source sounds like right now, spread over the bearing bins.
    glm::vec2 origin = my_spaceship->getPosition();
    std::vector<float> row(bearing_bins, 0.0f);
    // Every moving object is heard (ships, creatures, torpedoes); terrain and stopped objects are silent.
    foreach(SpaceObject, obj, space_object_list)
    {
        if (obj == my_spaceship)
            continue;
        float level = passiveLoudness(glm::length(obj->getVelocity()), glm::length(obj->getPosition() - origin));
        if (level > 0.01f)
            passiveAddSource(row, passiveBearing(origin, obj->getPosition()), level, trace_width);
    }
    float floor = passiveNoiseFloor(glm::length(my_spaceship->getVelocity()));

    for(int index = first + 1; index <= last; index++)
    {
        int bin = index % bearing_bins;
        float grain = random(0.0f, 1.0f);
        float heard_noise = floor * (0.3f + 1.4f * grain * grain);
        noise[size_t(bin)] = heard_noise;
        noise_seed[size_t(bin)] = uint32_t(irandom(0, 0x7FFFFFFF));
        // A source has to stand out from the noise to be heard: fast is deaf.
        // The new sweep replaces what this bearing showed, also when it is silent now.
        signal[size_t(bin)] = std::max(0.0f, row[size_t(bin)] * random(0.8f, 1.0f) - heard_noise * 0.5f);
    }
}
