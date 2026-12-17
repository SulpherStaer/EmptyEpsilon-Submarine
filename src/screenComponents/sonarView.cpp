#include "sonarView.h"
#include "main.h"
#include "playerInfo.h"
#include "factionInfo.h"
#include "soundManager.h"
#include "vectorUtils.h"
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
static constexpr float echo_flash_time = 0.6f;      // seconds an echo glows white before taking its own colour
static constexpr float position_error = 0.03f;      // echo offset as a fraction of its distance: sonar is never exact

static const glm::u8vec4 scope_background{4, 18, 24, 235};
static const glm::u8vec4 scope_line{150, 210, 200, 160};
static const glm::u8vec4 neutral_echo{60, 200, 255, 255};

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
        drawEchoes(renderer, center, radius / range, radius);
        if (ping_active)
        {
            float ring = (engine->getElapsedTime() - ping_start_time) * sound_speed * radius / range;
            float fade = std::max(0.0f, 1.0f - ring / radius);
            renderer.drawCircleOutline(center, ring, 10.0f, glm::u8vec4(200, 255, 255, uint8_t(40 * fade)));
            renderer.drawCircleOutline(center, ring, 3.0f, glm::u8vec4(220, 255, 255, uint8_t(220 * fade)));
        }
    }
    drawScope(renderer, center, radius);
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
        float alpha = 1.0f - age / echo_lifetime;
        float flash = std::max(0.0f, 1.0f - age / echo_flash_time);
        glm::u8vec4 color = glm::u8vec4(
            uint8_t(echo.color.r + (255 - echo.color.r) * flash),
            uint8_t(echo.color.g + (255 - echo.color.g) * flash),
            uint8_t(echo.color.b + (255 - echo.color.b) * flash),
            uint8_t(220 * alpha * alpha));

        // A blob of soft dots instead of an icon: big contacts give bigger, busier blobs.
        float spread = std::max(echo.radius * scale, 4.0f);
        int dot_count = std::min(14, 3 + int(spread / 3.0f));
        for(int n = 0; n < dot_count; n++)
        {
            float angle = noise(echo.seed, n * 3) * 360.0f;
            float distance = std::sqrt(noise(echo.seed, n * 3 + 1)) * spread;
            float dot_size = 1.5f + noise(echo.seed, n * 3 + 2) * 2.5f;
            renderer.fillCircle(position + vec2FromAngle(angle) * distance, dot_size, color);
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
        renderer.drawLine(center, center + vec2FromAngle(my_spaceship->getRotation()) * 16.0f, glm::u8vec4(255, 255, 255, 200));
        renderer.fillCircle(center, 4.0f, glm::u8vec4(255, 255, 255, 200));
    }
}
