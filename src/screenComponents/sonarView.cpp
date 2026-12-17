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
static constexpr float contact_outline_size = 10.0f; // pixels: a contact this big shows its own shape in the seabed picture
static constexpr float position_error = 0.03f;
// Contacts count as mid-water for the seabed picture, so their detached shadows land inside the scope
// (at the sub's own depth they would fall far beyond it). Purely visual; the game stays one 2D plane.
static constexpr float contact_height = 0.42f;      // seabed heights, as in the passive-vs-active mock-up      // echo offset as a fraction of its distance: sonar is never exact
static constexpr float terrain_pixels_per_bin = 2.6f; // seabed sample spacing on screen: fine speckle, bounded count
static constexpr float terrain_threshold = 0.02f;   // weaker seabed returns are as dark as the scope, so they are not drawn
static constexpr float terrain_hold = 4.0f;         // seconds at full strength: a full 18 km (long range) sweep stays whole until it ends
static constexpr float terrain_decay = 4.0f;        // then it fades as exp(-age / decay)
static constexpr float ghost_lifetime = 36.0f;      // a leviathan's echoes linger as ghosts over the next pings (12 s apart)
static constexpr float ghost_decay = 18.0f;
static constexpr float creature_height = 0.2f;      // creatures swim near the floor, so their shadows fall close behind them

// Scope colours per station (Sil, 2026-12-17): red-amber like a JW Fisher scanning sonar for Sonar and the main screen,
// red for Weapons, sea-green for Helms, each matching its station's UI theme.
class ScopeColors
{
public:
    glm::u8vec4 background;
    glm::u8vec4 line;
    glm::u8vec4 phosphor;
    glm::u8vec4 ring;       // bright core of the ping ring
};
static const ScopeColors scope_palettes[3] = {
    {{10, 3, 2, 240}, {210, 120, 60, 150}, {255, 150, 60, 255}, {255, 220, 170, 255}},     // ESonarPalette::Amber
    {{12, 2, 2, 240}, {220, 70, 60, 150}, {255, 60, 50, 255}, {255, 205, 195, 255}},       // ESonarPalette::Red
    {{2, 10, 7, 240}, {90, 190, 130, 150}, {110, 235, 160, 255}, {205, 255, 220, 255}},    // ESonarPalette::SeaGreen
};
// Contacts: white core and cyan halo, so they stand out from the red-orange seabed.
static const glm::u8vec4 echo_core{255, 255, 255, 255};
static const glm::u8vec4 echo_halo{80, 220, 255, 255};

// Cheap repeatable pseudo-random value in [0, 1], so an echo's position error stays put from frame to frame.
static float noise(uint32_t seed, uint32_t index)
{
    uint32_t hash = seed * 747796405u + index * 2891336453u;
    hash ^= hash >> 16;
    hash *= 2246822519u;
    hash ^= hash >> 13;
    hash *= 0x45d9f3bu;     // a second round, so neighbouring indices don't line up into a lattice (creature speckle)
    hash ^= hash >> 16;
    return float(hash & 0xFFFF) / 65535.0f;
}

static bool returnsEcho(P<SpaceObject> obj)
{
    return P<SpaceShip>(obj) || P<SpaceStation>(obj) || P<Asteroid>(obj) || P<Artifact>(obj)
        || P<Mine>(obj) || P<SupplyDrop>(obj) || P<ScanProbe>(obj) || P<MissileWeapon>(obj);
}

// A creature's look comes from its template's radar trace, so a new creature template in Lua can reuse one.
static ECreatureLook creatureLook(P<SpaceObject> obj)
{
    P<SpaceShip> ship = obj;
    if (!ship)
        return ECreatureLook::None;
    const string& trace = ship->radar_trace;
    if (trace.find("radar/creature_fish") == 0)
        return ECreatureLook::Fish;
    if (trace.find("radar/creature_shark") == 0)
        return ECreatureLook::Shark;
    if (trace.find("radar/creature_kraken") == 0)
        return ECreatureLook::Kraken;
    if (trace.find("radar/creature_leviathan") == 0)
        return ECreatureLook::Leviathan;
    return ECreatureLook::None;
}

// Faction colour for a thin ring around ship and station echoes; fully transparent for everything else.
static glm::u8vec4 echoColor(P<SpaceObject> obj)
{
    if (P<ShipTemplateBasedObject>(obj) && factionInfo[obj->getFactionId()])
        return factionInfo[obj->getFactionId()]->getGMColor();
    return glm::u8vec4(0, 0, 0, 0);
}

GuiSonarView::GuiSonarView(GuiContainer* owner, string id)
: GuiElement(owner, id), last_ping_count(-1), ping_start_time(0.0f), previous_ring_distance(0.0f),
  ping_active(false), play_sound(false), show_bearing_labels(true)
{
}

glm::u8vec4 GuiSonarView::headingColor() const
{
    glm::u8vec4 color = scope_palettes[int(palette)].line;
    color.a = 255;
    return color;
}

void GuiSonarView::onDraw(sp::RenderTarget& renderer)
{
    glm::vec2 center = getCenterPoint();
    float radius = std::min(rect.size.x, rect.size.y) / 2.0f - (show_bearing_labels ? 30.0f : 4.0f) - passiveRim();
    if (radius <= 0.0f)
        return;

    renderer.fillCircle(center, radius, scope_palettes[int(palette)].background);
    // Passive strobes first, so active terrain and echoes stay readable on top.
    if (show_passive)
        passive.draw(renderer, center, radius);
    if (my_spaceship)
    {
        float range = my_spaceship->getSonarPingRange();
        updatePing(range, radius);
        drawTerrain(renderer, center, radius / range, radius);
        drawEchoes(renderer, center, radius / range, radius);
        if (ping_active)
            drawPingRing(renderer, center, (engine->getElapsedTime() - ping_start_time) * sound_speed * radius / range, radius);
    }
    drawScope(renderer, center, radius);
    drawCrtEffects(renderer, center, radius);
    if (show_passive)
        passive.drawRimBars(renderer, center, radius, passiveRim() - 6.0f);
}

void GuiSonarView::drawPingRing(sp::RenderTarget& renderer, glm::vec2 center, float ring, float radius)
{
    float fade = std::max(0.0f, 1.0f - ring / radius);
    const glm::u8vec4 phosphor = scope_palettes[int(palette)].phosphor;
    const glm::u8vec4 core = scope_palettes[int(palette)].ring;
    // Afterglow trail: the phosphor behind the ring is still glowing as it moves on.
    for(int n = 1; n <= 6; n++)
    {
        float trail = ring - n * 6.0f;
        if (trail > 0.0f)
            renderer.drawCircleOutline(center, trail, 6.0f, glm::u8vec4(phosphor.r, phosphor.g, phosphor.b, uint8_t(50 * fade / n)));
    }
    renderer.drawCircleOutline(center, ring, 10.0f, glm::u8vec4(phosphor.r, phosphor.g, phosphor.b, uint8_t(60 * fade)));
    renderer.drawCircleOutline(center, ring, 3.0f, glm::u8vec4(core.r, core.g, core.b, uint8_t(230 * fade)));
}

void GuiSonarView::drawCrtEffects(sp::RenderTarget& renderer, glm::vec2 center, float radius)
{
    const glm::u8vec4 phosphor = scope_palettes[int(palette)].phosphor;
    // Scanlines, clipped to the round scope.
    for(float y = -radius; y < radius; y += scanline_spacing)
    {
        float half_width = std::sqrt(radius * radius - y * y);
        renderer.drawLine(center + glm::vec2(-half_width, y), center + glm::vec2(half_width, y), glm::u8vec4(0, 0, 0, 15));   // light, so the picture stays as crisp as the stills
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

void GuiSonarView::updatePing(float range, float radius)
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
            sampleTerrain(my_spaceship->getPosition(), range, now, radius);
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
            ECreatureLook look = creatureLook(obj);
            glm::u8vec4 color = look == ECreatureLook::None ? echoColor(obj) : glm::u8vec4(0, 0, 0, 0);    // creatures get no faction ring
            echoes.push_back(Echo{obj->getPosition() + error, obj->getRadius(), color, now, seed, look, obj->getRotation()});
        }
    }
    previous_ring_distance = ring_distance;
    if (ring_distance > range)
        ping_active = false;
}

void GuiSonarView::sampleTerrain(glm::vec2 origin, float range, float now, float radius)
{
    if (!gameGlobalInfo)
        return;
    if (terrain_pings.size() > 1)
        terrain_pings.erase(terrain_pings.begin());
    // Sample spacing follows the scope's size on screen, so a small scope costs less.
    int bin_count = std::clamp(int(radius / terrain_pixels_per_bin), 40, 200);
    int bearing_count = bin_count * 9 / 2;
    float bin_size = range / float(bin_count);
    TerrainPing ping{origin, now, bin_size, bin_size, {}};
    // Contacts go into the same ping, so at short range a ship shows its outline and shadow among the rocks.
    // A ship is three overlapping spheres along its heading, roughly hull-shaped; anything else is one sphere.
    std::vector<SeabedObject> objects;
    foreach(SpaceObject, obj, space_object_list)
    {
        if (obj == my_spaceship || !returnsEcho(obj) || glm::length(obj->getPosition() - origin) > range + obj->getRadius())
            continue;
        ECreatureLook look = creatureLook(obj);
        if (look == ECreatureLook::Fish)
            continue;   // a school is too loose to cast a shadow
        if (look == ECreatureLook::Shark)
        {
            // Shadow only (the body is drawn in drawCreature), shaped like the body along its heading.
            glm::vec2 along = vec2FromAngle(obj->getRotation()) * obj->getRadius() * 0.8f;
            for(int part = 0; part < 4; part++)
                objects.push_back(SeabedObject{obj->getPosition() + along * (float(part) / 1.5f - 1.0f), obj->getRadius() * 0.45f, creature_height, false});
        }else if (look != ECreatureLook::None)
        {
            objects.push_back(SeabedObject{obj->getPosition(), obj->getRadius() * 0.8f, creature_height, false});
        }else if (P<SpaceShip>(obj))
        {
            glm::vec2 along = vec2FromAngle(obj->getRotation()) * obj->getRadius() * 0.6f;
            for(int part = -1; part <= 1; part++)
                objects.push_back(SeabedObject{obj->getPosition() + along * float(part), obj->getRadius() * 0.4f, contact_height});
        }else{
            objects.push_back(SeabedObject{obj->getPosition(), obj->getRadius(), contact_height});
        }
    }
    std::vector<float> returns = seabedSonarReturns(gameGlobalInfo->seabed_seed, gameGlobalInfo->seabed_features, origin, range,
        bearing_count, bin_count, uint32_t(last_ping_count), objects);
    for(int bin = 0; bin < bin_count; bin++)
    {
        float distance = float(bin + 1) * bin_size;
        // Near the ship the rays crowd together; keep every n-th bearing so returns don't pile up there.
        float arc = distance * 6.2831853f / float(bearing_count);
        int stride = std::max(1, int(bin_size / arc));
        for(int bearing = 0; bearing < bearing_count; bearing += stride)
        {
            float strength = returns[size_t(bearing * bin_count + bin)];
            if (strength < terrain_threshold)
                continue;
            glm::vec2 position = origin + vec2FromAngle(float(bearing) * 360.0f / float(bearing_count)) * distance;
            ping.samples.push_back(TerrainSample{position, distance, strength});
        }
    }
    ping.arc_per_distance = 6.2831853f / float(bearing_count);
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
            float cell = std::max(std::max(ping.bin_size, sample.distance * ping.arc_per_distance) * scale, 1.5f);
            glm::vec2 position = center + (sample.position - origin) * scale;
            if (glm::length(position - center) > radius - cell * 0.5f)
                continue;
            // Full palette colour while fresh, like the offline stills (seabed_render); the fade only lowers alpha.
            glm::u8vec4 color = seabedReturnColor(sample.strength, palette);
            color.a = uint8_t(255.0f * std::exp(-std::max(0.0f, age - terrain_hold) / terrain_decay));
            if (color.a < 4)
                continue;
            renderer.fillRect(sp::Rect(position.x - cell * 0.5f, position.y - cell * 0.5f, cell, cell), color);
        }
    }
}

void GuiSonarView::drawEchoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius)
{
    float now = engine->getElapsedTime();
    echoes.erase(std::remove_if(echoes.begin(), echoes.end(), [now](const Echo& echo) {
        return now - echo.time > (echo.look == ECreatureLook::Leviathan ? ghost_lifetime : echo_lifetime);
    }), echoes.end());

    glm::vec2 origin = my_spaceship->getPosition();
    for(const Echo& echo : echoes)
    {
        glm::vec2 position = center + (echo.position - origin) * scale;
        if (glm::length(position - center) > radius)
            continue;
        float age = now - echo.time;
        if (echo.look != ECreatureLook::None)
        {
            drawCreature(renderer, echo, position, center, scale, radius, std::exp(-age / (echo.look == ECreatureLook::Leviathan ? ghost_decay : echo_decay)));
            continue;
        }
        float alpha = std::exp(-age / echo_decay);
        float flash = std::max(0.0f, 1.0f - age / echo_flash_time);
        glm::u8vec4 color = glm::u8vec4(echo_core.r, echo_core.g, echo_core.b, uint8_t(230 * alpha));
        // The halo is brightest just after the hit, then settles to a steady cyan glow.
        glm::u8vec4 glow = glm::u8vec4(echo_halo.r, echo_halo.g, echo_halo.b, uint8_t((160 + 95 * flash) * alpha));

        // A small white dot in a cyan halo, on top of the contact's own return and shadow in the seabed picture.
        // Once a contact is big enough on screen that the ping draws its outline (short range), only a halo marks it.
        float spread = std::max(echo.radius * scale, 4.0f);
        if (spread < contact_outline_size)
        {
            renderer.fillCircle(position, 5.0f, glow);
            renderer.fillCircle(position, 2.5f, color);
        }else{
            renderer.drawCircleOutline(position, spread + 3.0f, 2.0f, glow);
        }
        if (echo.color.a > 0)
            renderer.drawCircleOutline(position, spread + 6.0f, 2.0f, glm::u8vec4(echo.color.r, echo.color.g, echo.color.b, uint8_t(220 * alpha)));
    }
}

void GuiSonarView::speckle(sp::RenderTarget& renderer, glm::vec2 position, glm::vec2 center, float radius, float strength, float alpha)
{
    if (glm::length(position - center) > radius - terrain_pixels_per_bin * 0.5f)
        return;     // stay inside the scope, like the seabed picture
    glm::u8vec4 color = seabedReturnColor(strength, palette);
    color.a = uint8_t(255.0f * std::clamp(alpha, 0.0f, 1.0f));
    const float cell = terrain_pixels_per_bin;     // the same grain as the seabed picture
    renderer.fillRect(sp::Rect(position.x - cell * 0.5f, position.y - cell * 0.5f, cell, cell), color);
}

// Creatures are drawn as speckle in the scope's own palette, shaped by their look (mock-up I, panels A-D).
// The echo's seed includes the ping count, so every ping draws a fresh pattern, and the kraken a new shape.
void GuiSonarView::drawCreature(sp::RenderTarget& renderer, const Echo& echo, glm::vec2 position, glm::vec2 center, float scale, float radius, float alpha)
{
    const uint32_t seed = echo.seed;
    const float size = std::max(echo.radius * scale, 4.0f);    // pixels
    const glm::vec2 along = vec2FromAngle(echo.heading);
    const glm::vec2 side(-along.y, along.x);
    auto spread = [seed](uint32_t index) {   // -1..1, denser in the middle (sum of two uniform values)
        return noise(seed, index) + noise(seed, index + 7919u) - 1.0f;
    };
    switch(echo.look)
    {
    case ECreatureLook::Fish:
    {
        // A school of sparks; each one blinks on its own about ten times a second, so the cloud shimmers.
        uint32_t frame = uint32_t(engine->getElapsedTime() * 10.0f);
        for(uint32_t index = 0; index < 70; index++)
        {
            if (noise(seed + frame * 104729u, index) < 0.3f)
                continue;
            glm::vec2 offset(spread(index * 2u), spread(index * 2u + 1u));
            speckle(renderer, position + offset * size * 2.5f, center, radius, 0.8f + 0.2f * noise(seed, index + 500u), alpha);
        }
        break;
    }
    case ECreatureLook::Shark:
    {
        // A slightly bent body along the heading, thickest just behind the head, tapering to the tail.
        int count = std::clamp(int(size * 12.0f), 30, 400);
        for(int index = 0; index < count; index++)
        {
            float t = noise(seed, uint32_t(index) * 2u) * 2.0f - 1.0f;     // -1 tail .. 1 head
            float width = size * 0.4f * std::sqrt(1.0f - t * t) * (0.7f + 0.3f * t);
            float bend = size * 0.35f * t * t;
            float across = noise(seed, uint32_t(index) * 2u + 1u) * 2.0f - 1.0f;
            glm::vec2 point = position + along * (t * size * 1.6f) + side * (bend + across * width);
            speckle(renderer, point, center, radius, 0.55f + 0.45f * noise(seed, uint32_t(index) + 3000u), alpha);
        }
        break;
    }
    case ECreatureLook::Kraken:
    {
        // A lumpy body; its outline comes from the seed, so it changes with every ping.
        float phase_a = noise(seed, 200) * 6.2831853f;
        float phase_b = noise(seed, 201) * 6.2831853f;
        int count = std::clamp(int(size * 10.0f), 30, 350);
        for(int index = 0; index < count; index++)
        {
            float angle = noise(seed, uint32_t(index) * 2u) * 6.2831853f;
            float lump = 0.65f + 0.2f * std::sin(3.0f * angle + phase_a) + 0.15f * std::sin(5.0f * angle + phase_b);
            float reach = size * 0.8f * lump * std::sqrt(noise(seed, uint32_t(index) * 2u + 1u));
            speckle(renderer, position + glm::vec2(std::cos(angle), std::sin(angle)) * reach, center, radius, 0.5f + 0.5f * noise(seed, uint32_t(index) + 3000u), alpha);
        }
        // Tendrils: thin curling lines of speckle reaching out from the body, fading towards their tips.
        int tendrils = 6 + int(noise(seed, 210) * 3.0f);
        for(int tendril = 0; tendril < tendrils; tendril++)
        {
            float base = (float(tendril) + noise(seed, 220u + uint32_t(tendril))) * 6.2831853f / float(tendrils);
            float length = size * (1.2f + 1.2f * noise(seed, 240u + uint32_t(tendril)));
            float curl = (noise(seed, 260u + uint32_t(tendril)) - 0.5f) * 1.6f;
            int steps = std::clamp(int(length / terrain_pixels_per_bin), 6, 60);
            for(int step = 1; step <= steps; step++)
            {
                float f = float(step) / float(steps);
                float angle = base + curl * f * f;
                glm::vec2 point = position + glm::vec2(std::cos(angle), std::sin(angle)) * (size * 0.5f + length * f);
                speckle(renderer, point, center, radius, 0.85f - 0.4f * f, alpha * (1.0f - 0.6f * f));
            }
        }
        break;
    }
    case ECreatureLook::Leviathan:
    {
        // A soft cloud with no edge: dense and bright in the middle, thinning out to nothing, stretched along its heading.
        int count = std::clamp(int(size * 10.0f), 60, 500);
        for(int index = 0; index < count; index++)
        {
            glm::vec2 offset(spread(uint32_t(index) * 2u), spread(uint32_t(index) * 2u + 1u));
            float falloff = std::max(0.0f, 1.0f - glm::length(offset));
            glm::vec2 point = position + along * (offset.x * size * 1.5f) + side * (offset.y * size);
            speckle(renderer, point, center, radius, 0.3f + 0.5f * falloff * noise(seed, uint32_t(index) + 3000u), alpha * (0.25f + 0.75f * falloff));
        }
        break;
    }
    case ECreatureLook::None:
        break;
    }
}

void GuiSonarView::drawScope(sp::RenderTarget& renderer, glm::vec2 center, float radius)
{
    const glm::u8vec4 scope_line = scope_palettes[int(palette)].line;
    const glm::u8vec4 phosphor = scope_palettes[int(palette)].phosphor;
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
            glm::vec2 label = center + direction * (radius + 16.0f + passiveRim());    // labels sit outside the rim bars
            renderer.drawText(sp::Rect(label.x, label.y, 0, 0), string(bearing), sp::Alignment::Center, 16, bold_font, scope_line);
        }
    }

    if (my_spaceship)
    {
        renderer.drawLine(center, center + vec2FromAngle(my_spaceship->getRotation()) * 16.0f, phosphor);
        renderer.fillCircle(center, 4.0f, phosphor);
    }
}
