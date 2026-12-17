#include "sonarView.h"
#include "main.h"
#include "playerInfo.h"
#include "gameGlobalInfo.h"
#include "seabed.h"
#include "factionInfo.h"
#include "soundManager.h"
#include "vectorUtils.h"
#include <algorithm>
#include <cmath>
#include "spaceObjects/playerSpaceship.h"
#include "spaceObjects/spaceStation.h"
#include "spaceObjects/asteroid.h"
#include "spaceObjects/artifact.h"
#include "spaceObjects/mine.h"
#include "spaceObjects/supplyDrop.h"
#include "spaceObjects/scanProbe.h"
#include "spaceObjects/missiles/missileWeapon.h"

static constexpr float sound_speed = 5000.0f;       // world units per second the ping ring travels
static constexpr float echo_lifetime = 12.0f;       // seconds before an echo has faded out completely
static constexpr float echo_decay = 3.0f;           // phosphor afterglow: brightness falls off as exp(-age / decay)
static constexpr float echo_flash_time = 0.6f;      // seconds an echo glows white before taking its own colour
static constexpr float scanline_spacing = 3.0f;     // pixels between CRT scanlines
static constexpr float position_error = 0.03f;      // echo offset as a fraction of its distance: sonar is never exact
static constexpr float terrain_relief = 1500.0f;    // world units between the deepest floor and the shallowest rock
static constexpr float terrain_listener_depth = 1300.0f; // the sonar's height above the deepest floor, just below the highest rock
static constexpr int terrain_bearings = 360;        // rays per ping
static constexpr float terrain_bin_size = 250.0f;   // world units between samples along a ray
static constexpr float terrain_alpha = 140.0f;      // brightest seabed return, well below contact echoes

// Green phosphor CRT palette. Ships keep their faction colour so hostiles stand out.
static const glm::u8vec4 scope_background{3, 14, 8, 240};
static const glm::u8vec4 scope_line{70, 200, 110, 150};
static const glm::u8vec4 phosphor{90, 255, 140, 255};
static const glm::u8vec4 neutral_echo = phosphor;

// Cheap repeatable pseudo-random value in [0, 1], so a blob keeps its shape from frame to frame.
static float noise(uint32_t seed, uint32_t index)
{
    uint32_t hash = seed * 747796405u + index * 2891336453u;
    hash ^= hash >> 16;
    hash *= 2246822519u;
    hash ^= hash >> 13;
    return float(hash & 0xFFFF) / 65535.0f;
}

static bool returnsEcho(P<SpaceObject> obj)
{
    return P<SpaceShip>(obj) || P<SpaceStation>(obj) || P<Asteroid>(obj) || P<Artifact>(obj)
        || P<Mine>(obj) || P<SupplyDrop>(obj) || P<ScanProbe>(obj) || P<MissileWeapon>(obj);
}

static glm::u8vec4 echoColor(P<SpaceObject> obj)
{
    if (P<ShipTemplateBasedObject>(obj) && factionInfo[obj->getFactionId()])
        return factionInfo[obj->getFactionId()]->getGMColor();
    return neutral_echo;
}

GuiSonarView::GuiSonarView(GuiContainer* owner, string id)
: GuiElement(owner, id), last_ping_count(-1), ping_start_time(0.0f), previous_ring_distance(0.0f),
  ping_active(false), play_sound(false), show_bearing_labels(true)
{
}

void GuiSonarView::onDraw(sp::RenderTarget& renderer)
{
    glm::vec2 center = getCenterPoint();
    float radius = std::min(rect.size.x, rect.size.y) / 2.0f - (show_bearing_labels ? 30.0f : 4.0f);
    if (radius <= 0.0f)
        return;

    renderer.fillCircle(center, radius, scope_background);
    if (my_spaceship)
    {
        float range = my_spaceship->getSonarRange();
        updatePing(range);
        drawTerrain(renderer, center, radius / range, radius);
        drawEchoes(renderer, center, radius / range, radius);
        if (ping_active)
            drawPingRing(renderer, center, (engine->getElapsedTime() - ping_start_time) * sound_speed * radius / range, radius);
    }
    drawScope(renderer, center, radius);
    drawCrtEffects(renderer, center, radius);
}

void GuiSonarView::drawPingRing(sp::RenderTarget& renderer, glm::vec2 center, float ring, float radius)
{
    float fade = std::max(0.0f, 1.0f - ring / radius);
    // Afterglow trail: the phosphor behind the ring is still glowing as it moves on.
    for(int n = 1; n <= 6; n++)
    {
        float trail = ring - n * 6.0f;
        if (trail > 0.0f)
            renderer.drawCircleOutline(center, trail, 6.0f, glm::u8vec4(phosphor.r, phosphor.g, phosphor.b, uint8_t(50 * fade / n)));
    }
    renderer.drawCircleOutline(center, ring, 10.0f, glm::u8vec4(phosphor.r, phosphor.g, phosphor.b, uint8_t(60 * fade)));
    renderer.drawCircleOutline(center, ring, 3.0f, glm::u8vec4(210, 255, 220, uint8_t(230 * fade)));
}

void GuiSonarView::drawCrtEffects(sp::RenderTarget& renderer, glm::vec2 center, float radius)
{
    // Scanlines, clipped to the round scope.
    for(float y = -radius; y < radius; y += scanline_spacing)
    {
        float half_width = std::sqrt(radius * radius - y * y);
        renderer.drawLine(center + glm::vec2(-half_width, y), center + glm::vec2(half_width, y), glm::u8vec4(0, 0, 0, 70));
    }
    // A faint bright band rolling down the tube, like an old CRT's refresh.
    float band = std::fmod(engine->getElapsedTime() * 60.0f, radius * 4.0f) - radius * 2.0f;
    for(float y = band; y < band + 40.0f; y += scanline_spacing)
    {
        if (y <= -radius || y >= radius)
            continue;
        float half_width = std::sqrt(radius * radius - y * y);
        renderer.drawLine(center + glm::vec2(-half_width, y), center + glm::vec2(half_width, y), glm::u8vec4(phosphor.r, phosphor.g, phosphor.b, 6));
    }
    // Vignette: the tube darkens towards its curved edge.
    for(int n = 0; n < 8; n++)
        renderer.drawCircleOutline(center, radius - n * 4.0f, 4.0f, glm::u8vec4(0, 0, 0, uint8_t(16 * (8 - n))));
}

void GuiSonarView::updatePing(float range)
{
    float now = engine->getElapsedTime();
    if (my_spaceship->getSonarPingCount() != last_ping_count)
    {
        // The first frame only syncs the counter, so opening a station does not replay an old ping.
        if (last_ping_count >= 0)
        {
            ping_active = true;
            ping_start_time = now;
            previous_ring_distance = 0.0f;
            sampleTerrain(my_spaceship->getPosition(), range, now);
            if (play_sound)
                soundManager->playSound("sfx/customFrontier/sonar-ping.wav");
        }
        last_ping_count = my_spaceship->getSonarPingCount();
    }
    if (!ping_active)
        return;

    float ring_distance = (now - ping_start_time) * sound_speed;
    glm::vec2 origin = my_spaceship->getPosition();
    foreach(SpaceObject, obj, space_object_list)
    {
        if (obj == my_spaceship || !returnsEcho(obj))
            continue;
        float distance = glm::length(obj->getPosition() - origin);
        if (distance > previous_ring_distance && distance <= ring_distance && distance <= range)
        {
            uint32_t seed = uint32_t(obj->getMultiplayerId()) * 31u + uint32_t(last_ping_count);
            glm::vec2 error = glm::vec2(noise(seed, 100) - 0.5f, noise(seed, 101) - 0.5f) * distance * position_error;
            echoes.push_back(Echo{obj->getPosition() + error, obj->getRadius(), echoColor(obj), now, seed});
        }
    }
    previous_ring_distance = ring_distance;
    if (ring_distance > range)
        ping_active = false;
}

void GuiSonarView::sampleTerrain(glm::vec2 origin, float range, float now)
{
    if (!gameGlobalInfo)
        return;
    if (terrain_pings.size() > 1)
        terrain_pings.erase(terrain_pings.begin());
    TerrainPing ping{origin, now, {}};

    // Copy the cached heights around the ship into a flat grid once, so the rays below sample it cheaply.
    glm::ivec2 low = glm::ivec2(glm::floor((origin - range) / seabed_cell_size)) - 1;
    int grid_size = int(std::ceil(range * 2.0f / seabed_cell_size)) + 3;
    std::vector<float> grid(size_t(grid_size * grid_size));
    for(int x = 0; x < grid_size; x++)
        for(int y = 0; y < grid_size; y++)
            grid[size_t(x * grid_size + y)] = seabedCellHeight(gameGlobalInfo->seabed_seed, gameGlobalInfo->seabed_features, low + glm::ivec2(x, y));
    auto elevation = [&](glm::vec2 position) {
        glm::vec2 cell = position / seabed_cell_size - glm::vec2(low);
        int x = std::clamp(int(std::floor(cell.x)), 0, grid_size - 2);
        int y = std::clamp(int(std::floor(cell.y)), 0, grid_size - 2);
        float blend_x = cell.x - float(x);
        float blend_y = cell.y - float(y);
        float top = grid[size_t(x * grid_size + y)] + (grid[size_t((x + 1) * grid_size + y)] - grid[size_t(x * grid_size + y)]) * blend_x;
        float bottom = grid[size_t(x * grid_size + y + 1)] + (grid[size_t((x + 1) * grid_size + y + 1)] - grid[size_t(x * grid_size + y + 1)]) * blend_x;
        return (top + (bottom - top) * blend_y) * terrain_relief;
    };

    // March each bearing outward, viewshed style: a cell below the steepest sight line so far is in acoustic shadow.
    int bin_count = int(range / terrain_bin_size);
    for(int bearing = 0; bearing < terrain_bearings; bearing++)
    {
        glm::vec2 direction = vec2FromAngle(float(bearing) * 360.0f / float(terrain_bearings));
        float horizon = -1.0e9f;
        for(int bin = 1; bin <= bin_count; bin++)
        {
            float distance = float(bin) * terrain_bin_size;
            glm::vec2 position = origin + direction * distance;
            float height = elevation(position);
            float sight = (height - terrain_listener_depth) / distance;
            if (sight < horizon)
                continue;
            horizon = sight;
            // Near the ship the rays crowd together; keep only every n-th bearing so returns don't pile up there.
            int stride = std::max(1, int(terrain_bin_size / (distance * glm::radians(360.0f / float(terrain_bearings)))));
            if (bearing % stride != 0)
                continue;

            // Slopes facing the ship send the sound back; flat floor at a grazing angle barely does.
            float step = seabed_cell_size * 0.5f;
            glm::vec3 normal = glm::normalize(glm::vec3(
                elevation(position - glm::vec2(step, 0.0f)) - elevation(position + glm::vec2(step, 0.0f)),
                elevation(position - glm::vec2(0.0f, step)) - elevation(position + glm::vec2(0.0f, step)),
                step * 2.0f));
            glm::vec3 to_ship = glm::normalize(glm::vec3(-direction * distance, terrain_listener_depth - height));
            float facing = std::max(0.0f, glm::dot(normal, to_ship));
            float speckle = 0.5f + noise(uint32_t(bearing), uint32_t(bin) + uint32_t(last_ping_count) * 977u);
            float brightness = facing * speckle * (1.0f - 0.6f * distance / range);
            if (brightness > 0.02f)
                ping.samples.push_back(TerrainSample{position, distance, std::min(brightness, 1.0f)});
        }
    }
    terrain_pings.push_back(std::move(ping));
}

void GuiSonarView::drawTerrain(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius)
{
    float now = engine->getElapsedTime();
    glm::vec2 origin = my_spaceship->getPosition();
    for(size_t index = 0; index < terrain_pings.size(); index++)
    {
        const TerrainPing& ping = terrain_pings[index];
        const TerrainPing* newer = index + 1 < terrain_pings.size() ? &terrain_pings[index + 1] : nullptr;
        float newer_ring = newer ? (now - newer->time) * sound_speed : 0.0f;
        for(const TerrainSample& sample : ping.samples)
        {
            float age = now - ping.time - sample.distance / sound_speed;
            if (age < 0.0f || age > echo_lifetime)
                continue;
            if (newer && glm::length(sample.position - newer->origin) <= newer_ring)
                continue;
            float cell = std::max(std::max(terrain_bin_size, sample.distance * glm::radians(360.0f / float(terrain_bearings))) * scale, 1.5f);
            glm::vec2 position = center + (sample.position - origin) * scale;
            if (glm::length(position - center) > radius - cell * 0.5f)
                continue;
            float alpha = terrain_alpha * sample.brightness * std::exp(-age / echo_decay);
            if (alpha < 2.0f)
                continue;
            renderer.fillRect(sp::Rect(position.x - cell * 0.5f, position.y - cell * 0.5f, cell, cell), glm::u8vec4(phosphor.r, phosphor.g, phosphor.b, uint8_t(alpha)));
        }
    }
}

void GuiSonarView::drawEchoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius)
{
    float now = engine->getElapsedTime();
    echoes.erase(std::remove_if(echoes.begin(), echoes.end(), [now](const Echo& echo) {
        return now - echo.time > echo_lifetime;
    }), echoes.end());

    glm::vec2 origin = my_spaceship->getPosition();
    for(const Echo& echo : echoes)
    {
        glm::vec2 position = center + (echo.position - origin) * scale;
        if (glm::length(position - center) > radius)
            continue;
        float age = now - echo.time;
        float alpha = std::exp(-age / echo_decay);
        float flash = std::max(0.0f, 1.0f - age / echo_flash_time);
        glm::u8vec4 color = glm::u8vec4(
            uint8_t(echo.color.r + (255 - echo.color.r) * flash),
            uint8_t(echo.color.g + (255 - echo.color.g) * flash),
            uint8_t(echo.color.b + (255 - echo.color.b) * flash),
            uint8_t(230 * alpha));
        glm::u8vec4 glow = glm::u8vec4(color.r, color.g, color.b, uint8_t(color.a / 6));

        // A blob of soft dots instead of an icon: big contacts give bigger, busier blobs.
        float spread = std::max(echo.radius * scale, 4.0f);
        int dot_count = std::min(14, 3 + int(spread / 3.0f));
        for(int n = 0; n < dot_count; n++)
        {
            float angle = noise(echo.seed, n * 3) * 360.0f;
            float distance = std::sqrt(noise(echo.seed, n * 3 + 1)) * spread;
            float dot_size = 1.5f + noise(echo.seed, n * 3 + 2) * 2.5f;
            glm::vec2 dot = position + vec2FromAngle(angle) * distance;
            renderer.fillCircle(dot, dot_size * 2.5f, glow);
            renderer.fillCircle(dot, dot_size, color);
        }
    }
}

void GuiSonarView::drawScope(sp::RenderTarget& renderer, glm::vec2 center, float radius)
{
    for(int ring = 1; ring < 4; ring++)
        renderer.drawCircleOutline(center, radius * ring / 4.0f, 1.0f, glm::u8vec4(scope_line.r, scope_line.g, scope_line.b, 30));
    renderer.drawCircleOutline(center, radius, 2.0f, scope_line);

    // Bearing ticks: 0 is up, clockwise, like the helms heading.
    for(int bearing = 0; bearing < 360; bearing += 10)
    {
        glm::vec2 direction = vec2FromAngle(float(bearing) - 90.0f);
        float length = (bearing % 30 == 0) ? 12.0f : 6.0f;
        renderer.drawLine(center + direction * (radius - length), center + direction * radius, scope_line);
        if (show_bearing_labels && bearing % 30 == 0)
        {
            glm::vec2 label = center + direction * (radius + 16.0f);
            renderer.drawText(sp::Rect(label.x, label.y, 0, 0), string(bearing), sp::Alignment::Center, 16, bold_font, scope_line);
        }
    }

    if (my_spaceship)
    {
        renderer.drawLine(center, center + vec2FromAngle(my_spaceship->getRotation()) * 16.0f, phosphor);
        renderer.fillCircle(center, 4.0f, phosphor);
    }
}
