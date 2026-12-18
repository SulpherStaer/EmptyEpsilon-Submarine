#include <i18n.h>
#include "sonarMemory.h"
#include "main.h"
#include "playerInfo.h"
#include "gameGlobalInfo.h"
#include "passiveSonar.h"
#include "seabed.h"
#include "vectorUtils.h"
#include "spaceObjects/playerSpaceship.h"
#include "spaceObjects/asteroid.h"
#include "spaceObjects/mine.h"
#include "spaceObjects/missiles/missileWeapon.h"
#include <algorithm>
#include <cmath>
#include <iterator>

static constexpr int floor_tile_cells = 16;
static constexpr float floor_cell_pixels = 4.0f;    // smallest cell on screen
static constexpr float floor_finest_cell = 12.5f;   // world units, doubled per zoom step
static constexpr int floor_budget = 600;            // sight lines per frame: a ping is worked in before its ring arrives
// Seabed heights where the next shade starts; the last is a wall.
static constexpr float floor_levels[] = {0.25f, 0.4f, 0.55f, 0.7f, seabed_listener_height};
static const glm::u8vec4 floor_shades[] = {{9, 34, 27, 255}, {14, 52, 39, 255}, {22, 74, 53, 255}, {34, 98, 70, 255}, {50, 124, 88, 255}, {120, 178, 142, 255}};
static const glm::u8vec4 floor_dim_shades[] = {{5, 13, 12, 255}, {7, 19, 16, 255}, {10, 27, 22, 255}, {14, 35, 28, 255}, {19, 44, 35, 255}, {52, 70, 62, 255}};
static constexpr int cover_cells = 46;              // cells across the scope
static constexpr int cover_cells_per_frame = 40;    // a full map takes about a second
static constexpr float sonar_clearance = 300.0f;    // plus the target's radius, as in GuiSonarView::updatePing

static constexpr float kraken_reach = 1900.0f;       // ARM_LENGTH in scripts/creatures.lua, plus the echoes' position errors

static constexpr float kraken_min_size = 30.0f;      // pixels; zoomed out, the body stays recognisable

static const glm::u8vec4 enemy_color{255, 90, 70, 255};
static const glm::u8vec4 friendly_color{80, 220, 255, 255};
static const glm::u8vec4 neutral_color{225, 230, 225, 255};
static const glm::u8vec4 hidden_color{130, 255, 160, 255};
static const glm::u8vec4 cover_color{70, 120, 255, 60};

// Whether rock leaves the sound path between a sonar and something at target clear.
static bool sonarSees(glm::vec2 sonar, glm::vec2 target, float target_radius)
{
    return !gameGlobalInfo || seabedLineOfSight(gameGlobalInfo->seabed_seed, gameGlobalInfo->seabed_features, sonar, target,
        seabed_listener_height * seabed_relief, target_radius + sonar_clearance);
}

static bool isCreature(P<SpaceObject> obj)
{
    P<ShipTemplateBasedObject> ship = obj;
    return ship && ship->radar_trace.find("radar/creature_") == 0;
}

static bool isArmTip(P<SpaceObject> obj)
{
    P<ShipTemplateBasedObject> ship = obj;
    return ship && ship->radar_trace.find("radar/creature_tentacle") == 0;
}

static string contactName(P<SpaceObject> obj)
{
    if (isArmTip(obj))
        return tr("sonar", "Kraken arm");
    P<ShipTemplateBasedObject> ship = obj;
    if (ship)
        return ship->getTypeName();
    if (P<MissileWeapon>(obj))
        return tr("sonar", "Torpedo");
    if (P<Mine>(obj))
        return tr("sonar", "Mine");
    if (P<Asteroid>(obj))
        return tr("sonar", "Rock");
    return tr("sonar", "Object");
}

static glm::u8vec4 contactColor(P<SpaceObject> obj)
{
    if (my_spaceship->isEnemy(obj))
        return enemy_color;
    return my_spaceship->isFriendly(obj) ? friendly_color : neutral_color;
}

static bool isHeard(P<SpaceObject> obj)
{
    return passiveHeard(glm::length(obj->getVelocity()), glm::length(obj->getPosition() - my_spaceship->getPosition()),
        glm::length(my_spaceship->getVelocity()));
}

void SonarMemoryLayer::echo(P<SpaceObject> obj, glm::vec2 position, float now)
{
    contacts[obj->getMultiplayerId()] = Contact{obj, position, obj->getRotation(), position - obj->getPosition(), now, false};
}

void SonarMemoryLayer::ping(glm::vec2 origin, float range)
{
    pings.push_back(Ping{origin, range});
}

// Works the pings a tile hasn't had yet into it, as far as the budget goes.
void SonarMemoryLayer::fillTile(FloorTile& tile, glm::vec2 corner, float cell, int& budget)
{
    auto cellCenter = [corner, cell](size_t index) {
        return corner + (glm::vec2(index % floor_tile_cells, index / floor_tile_cells) + 0.5f) * cell;
    };
    if (tile.band.empty())
    {
        for(size_t index = 0; index < size_t(floor_tile_cells * floor_tile_cells); index++)
        {
            float height = seabedHeight(floor_seed, floor_features, cellCenter(index), false);
            tile.band.push_back(uint8_t(std::upper_bound(std::begin(floor_levels), std::end(floor_levels), height) - std::begin(floor_levels)));
        }
        tile.seen_by.assign(tile.band.size(), -1);
        budget -= floor_tile_cells;     // heights are cheap next to sight lines
    }
    float tile_radius = cell * floor_tile_cells * 0.71f;
    glm::vec2 tile_center = corner + cell * floor_tile_cells * 0.5f;
    for(; tile.checked < pings.size() && budget > 0; tile.checked++)
    {
        const Ping& ping = pings[tile.checked];
        if (glm::length(tile_center - ping.origin) > ping.range + tile_radius)
            continue;
        for(size_t index = 0; index < tile.band.size(); index++)
        {
            glm::vec2 position = cellCenter(index);
            if (tile.seen_by[index] >= 0 || glm::length(position - ping.origin) > ping.range)
                continue;
            budget--;
            float top = seabedHeight(floor_seed, floor_features, position, false) * seabed_relief;
            if (seabedLineOfSight(floor_seed, floor_features, ping.origin, position, top, std::max(cell * 1.5f, 150.0f), false))
                tile.seen_by[index] = int32_t(tile.checked);
        }
    }
}

void SonarMemoryLayer::drawFloor(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius, float ring)
{
    if (!gameGlobalInfo)
        return;
    if (floor_seed != gameGlobalInfo->seabed_seed || floor_features != gameGlobalInfo->seabed_features)
    {
        floor_tiles.clear();
        floor_seed = gameGlobalInfo->seabed_seed;
        floor_features = gameGlobalInfo->seabed_features;
    }
    int zoom_step = 0;
    while(floor_finest_cell * float(1 << zoom_step) * scale < floor_cell_pixels)
        zoom_step++;
    float cell = floor_finest_cell * float(1 << zoom_step);
    float tile_size = cell * float(floor_tile_cells);
    float size = cell * scale;

    glm::vec2 own = my_spaceship->getPosition();
    glm::ivec2 first(glm::floor((own - radius / scale) / tile_size));
    glm::ivec2 last(glm::floor((own + radius / scale) / tile_size));
    int budget = floor_budget;
    for(int y = first.y; y <= last.y; y++)
    {
        for(int x = first.x; x <= last.x; x++)
        {
            glm::vec2 corner = glm::vec2(x, y) * tile_size;
            if (glm::length(corner + tile_size * 0.5f - own) > radius / scale + tile_size * 0.71f)
                continue;
            FloorTile& tile = floor_tiles[std::make_tuple(zoom_step, x, y)];
            if (budget > 0)
                fillTile(tile, corner, cell, budget);
            for(size_t index = 0; index < tile.band.size(); index++)
            {
                glm::vec2 world = corner + glm::vec2(index % floor_tile_cells, index / floor_tile_cells) * cell;
                glm::vec2 position = center + (world - own) * scale;
                if (glm::length(position + size * 0.5f - center) > radius - size * 0.7f)
                    continue;
                int32_t seen_by = tile.seen_by[index];
                bool seen = seen_by >= 0 && (size_t(seen_by) + 1 < pings.size() || glm::length(world - pings.back().origin) <= ring);
                renderer.fillRect(sp::Rect(position.x, position.y, size, size), (seen ? floor_shades : floor_dim_shades)[tile.band[index]]);
            }
        }
    }
}

void SonarMemoryLayer::ringPassed(glm::vec2 origin, float from, float to, float ping_start)
{
    for(auto it = contacts.begin(); it != contacts.end();)
    {
        const Contact& contact = it->second;
        float distance = glm::length(contact.position - origin);
        if (contact.time < ping_start && !contact.followed && distance > from && distance <= to
            && sonarSees(origin, contact.position, 0.0f))
            it = contacts.erase(it);
        else
            ++it;
    }
}

void SonarMemoryLayer::update(float now, float range)
{
    for(auto it = contacts.begin(); it != contacts.end();)
    {
        Contact& contact = it->second;
        if (!contact.object)
        {
            it = contacts.erase(it);
            continue;
        }
        contact.followed = isHeard(contact.object);
        if (contact.followed)
        {
            contact.position = contact.object->getPosition() + contact.error;
            contact.rotation = contact.object->getRotation();
            contact.time = now;
        }
        ++it;
    }
    listenForPings(now);
    updateCover(range);
}

void SonarMemoryLayer::listenForPings(float now)
{
    foreach(SpaceObject, obj, space_object_list)
    {
        P<SpaceShip> ship = obj;
        if (!ship || obj == my_spaceship)
            continue;
        int32_t count = ship->getSonarPingCount();
        auto known = ping_counts.find(obj->getMultiplayerId());
        // The first sighting only syncs the counter, so opening the station does not replay old pings.
        if (known != ping_counts.end() && known->second != count)
        {
            ping_time = now;
            ping_name = contactName(obj);
            ping_direction = glm::normalize(obj->getPosition() - my_spaceship->getPosition());
            ping_seen = glm::length(obj->getPosition() - my_spaceship->getPosition()) <= ship->getSonarPingRange()
                && sonarSees(obj->getPosition(), my_spaceship->getPosition(), my_spaceship->getRadius());
        }
        ping_counts[obj->getMultiplayerId()] = count;
    }
}

void SonarMemoryLayer::updateCover(float range)
{
    glm::vec2 own = my_spaceship->getPosition();
    const Contact* threat = nullptr;
    for(const auto& entry : contacts)
    {
        const Contact& contact = entry.second;
        if (!P<SpaceShip>(contact.object) || isCreature(contact.object) || !my_spaceship->isEnemy(contact.object))
            continue;
        if (!threat || glm::length(contact.position - own) < glm::length(threat->position - own))
            threat = &contact;
    }
    if (!threat || !gameGlobalInfo)
    {
        cover = ECover::Unknown;
        shown = pending = CoverGrid();
        return;
    }
    cover = sonarSees(threat->position, own, my_spaceship->getRadius()) ? ECover::Exposed : ECover::Hidden;

    if (pending.hidden.empty())
    {
        pending.threat = threat->position;
        pending.cell = range * 2.0f / float(cover_cells - 2);
        pending.corner = glm::floor((own - range) / pending.cell) * pending.cell;
    }
    for(int n = 0; n < cover_cells_per_frame; n++)
    {
        size_t index = pending.hidden.size();
        glm::vec2 position = pending.corner + (glm::vec2(index % cover_cells, index / cover_cells) + 0.5f) * pending.cell;
        bool wall = seabedHeight(gameGlobalInfo->seabed_seed, gameGlobalInfo->seabed_features, position, false) >= seabed_listener_height;
        pending.hidden.push_back(!wall && !sonarSees(pending.threat, position, my_spaceship->getRadius()));
        if (pending.hidden.size() == size_t(cover_cells * cover_cells))
        {
            shown = pending;
            pending = CoverGrid();
            return;
        }
    }
}

void SonarMemoryLayer::drawCover(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius)
{
    glm::vec2 own = my_spaceship->getPosition();
    float size = shown.cell * scale;
    for(size_t index = 0; index < shown.hidden.size(); index++)
    {
        if (!shown.hidden[index])
            continue;
        glm::vec2 corner = center + (shown.corner + glm::vec2(index % cover_cells, index / cover_cells) * shown.cell - own) * scale;
        if (glm::length(corner + size * 0.5f - center) < radius - size * 0.7f)
            renderer.fillRect(sp::Rect(corner.x, corner.y, size, size), cover_color);
    }
}

// Dark copies behind the text keep it readable over pale rock.
static void drawLabel(sp::RenderTarget& renderer, glm::vec2 position, string text, float size, sp::Font* font, glm::u8vec4 color)
{
    for(glm::vec2 offset : {glm::vec2(-1.5f, 0.0f), glm::vec2(1.5f, 0.0f), glm::vec2(0.0f, -1.5f), glm::vec2(0.0f, 1.5f)})
        renderer.drawText(sp::Rect(position.x + offset.x, position.y + offset.y, 0, 0), text, sp::Alignment::Center, size, font, glm::u8vec4(0, 0, 0, 220));
    renderer.drawText(sp::Rect(position.x, position.y, 0, 0), text, sp::Alignment::Center, size, font, color);
}

static string ageText(float age)
{
    if (age < 60.0f)
        return tr("sonar", "{seconds} s ago").format({{"seconds", string(int(age))}});
    return tr("sonar", "{minutes} min ago").format({{"minutes", string(int(age / 60.0f))}});
}

static bool isKrakenBody(P<SpaceObject> obj)
{
    P<ShipTemplateBasedObject> ship = obj;
    return ship && ship->radar_trace == "radar/creature_kraken.png";
}

static float krakenSize(P<SpaceObject> body, float scale)
{
    return std::max(body->getRadius() * 2.0f * scale, kraken_min_size);
}

const SonarMemoryLayer::Contact* SonarMemoryLayer::bodyOf(const Contact& arm) const
{
    if (!isArmTip(arm.object))
        return nullptr;
    const Contact* body = nullptr;
    float nearest = kraken_reach;
    for(const auto& entry : contacts)
    {
        float distance = glm::length(entry.second.position - arm.position);
        if (distance < nearest && isKrakenBody(entry.second.object))
        {
            body = &entry.second;
            nearest = distance;
        }
    }
    return body;
}

// A kraken is one contact: its arms are tapering curves from the head, not markers of their own.
void SonarMemoryLayer::drawArms(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius)
{
    static constexpr int segments = 10;
    glm::vec2 own = my_spaceship->getPosition();
    for(const auto& entry : contacts)
    {
        const Contact* body = bodyOf(entry.second);
        if (!body)
            continue;
        float body_size = krakenSize(body->object, scale);
        glm::vec2 start = center + (body->position - own) * scale + vec2FromAngle(body->rotation) * body_size * 0.5f * kraken_mouth;
        glm::vec2 line = center + (entry.second.position - own) * scale - start;
        float length = glm::length(line);
        if (length < 1.0f || glm::length(start - center) > radius - 8.0f || glm::length(start + line - center) > radius - 8.0f)
            continue;
        glm::vec2 side = glm::vec2(-line.y, line.x) / length;
        float bow = length * (entry.first % 2 == 0 ? 0.15f : -0.15f);
        std::vector<glm::vec2> strip;
        for(int n = 0; n <= segments; n++)
        {
            float along = float(n) / float(segments);
            glm::vec2 middle = start + line * along + side * bow * std::sin(along * 6.28f);
            float half_width = body_size * 0.07f * (1.0f - along) + 1.0f;
            strip.push_back(middle + side * half_width);
            strip.push_back(middle - side * half_width);
        }
        renderer.drawTriangleStrip(strip, contactColor(body->object));
    }
}

void SonarMemoryLayer::draw(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius, float now)
{
    glm::vec2 own = my_spaceship->getPosition();

    // Where an enemy ping just came from: red when it saw the sub, green when rock hid it.
    if (now - ping_time < ping_alert_time)
    {
        glm::u8vec4 color = ping_seen ? enemy_color : hidden_color;
        glm::vec2 side(-ping_direction.y, ping_direction.x);
        glm::vec2 tip = center + ping_direction * 45.0f;
        renderer.drawTriangleStrip({center + ping_direction * (radius - 4.0f) + side * 5.0f, center + ping_direction * (radius - 4.0f) - side * 5.0f,
            tip + ping_direction * 30.0f + side * 5.0f, tip + ping_direction * 30.0f - side * 5.0f}, glm::u8vec4(color.r, color.g, color.b, 150));
        renderer.drawTriangleStrip({tip, tip + ping_direction * 32.0f + side * 18.0f, tip + ping_direction * 32.0f - side * 18.0f}, color);
    }

    drawArms(renderer, center, scale, radius);
    P<SpaceObject> target = my_spaceship->getTarget();
    for(const auto& entry : contacts)
    {
        const Contact& contact = entry.second;
        glm::vec2 position = center + (contact.position - own) * scale;
        if (!contact.object || bodyOf(contact) || glm::length(position - center) > radius - 8.0f)
            continue;
        glm::u8vec4 color = contactColor(contact.object);
        float edge = 16.0f;
        // Filled while the computer follows it, hollow when this is only where it was last known. A kraken shows its shape.
        if (isKrakenBody(contact.object))
        {
            edge = std::max(edge, krakenSize(contact.object, scale) * 0.5f);
            renderer.drawRotatedSprite("radar/creature_kraken.png", position, edge * 2.0f, contact.rotation, color);
        }
        else if (contact.followed)
            renderer.fillCircle(position, 6.0f, color);
        else
            renderer.drawCircleOutline(position, 7.0f, 2.0f, color);
        if (contact.object == target)
            renderer.drawCircleOutline(position, edge + 3.0f, 3.0f, glm::u8vec4(255, 255, 255, 255));
        drawLabel(renderer, position + glm::vec2(0.0f, edge + 8.0f), contactName(contact.object), 20, bold_font, color);
        if (!contact.followed)
            drawLabel(renderer, position + glm::vec2(0.0f, edge + 26.0f), ageText(now - contact.time), 16, main_font, color);
    }

    // Noises no ping has found yet: which way and what it sounds like, not how far. Torpedoes have their own warning.
    foreach(SpaceObject, obj, space_object_list)
    {
        P<SpaceShip> ship = obj;
        if (!ship || obj == my_spaceship || isArmTip(obj) || contacts.count(obj->getMultiplayerId()) || !isHeard(obj))
            continue;
        glm::vec2 direction = glm::normalize(obj->getPosition() - own);
        glm::vec2 side(-direction.y, direction.x);
        glm::vec2 tip = center + direction * (radius - 4.0f);
        glm::u8vec4 color = contactColor(obj);
        renderer.drawTriangleStrip({tip, tip - direction * 18.0f + side * 10.0f, tip - direction * 18.0f - side * 10.0f}, color);
        glm::vec2 label = center + direction * (radius - 55.0f);
        drawLabel(renderer, label, contactName(obj), 18, bold_font, color);
    }
}

P<SpaceObject> SonarMemoryLayer::closestTo(glm::vec2 position, float max_range)
{
    P<SpaceObject> closest;
    for(const auto& entry : contacts)
    {
        const Contact& contact = entry.second;
        // A click anywhere on a kraken's big body counts.
        float distance = std::max(0.0f, glm::length(contact.position - position) - (isKrakenBody(contact.object) ? contact.object->getRadius() : 0.0f));
        if (distance > max_range || !contact.object || !contact.object->canBeTargetedBy(my_spaceship))
            continue;
        const Contact* body = bodyOf(contact);
        closest = body ? body->object : contact.object;     // clicking an arm picks the kraken
        max_range = distance;
    }
    return closest;
}

P<SpaceObject> SonarMemoryLayer::next(P<SpaceObject> current, bool enemies_only)
{
    P<SpaceObject> first;
    bool passed_current = false;
    for(const auto& entry : contacts)
    {
        P<SpaceObject> obj = entry.second.object;
        if (!obj || isArmTip(obj) || !obj->canBeTargetedBy(my_spaceship) || (enemies_only && !my_spaceship->isEnemy(obj)))
            continue;
        if (passed_current)
            return obj;
        if (!first)
            first = obj;
        passed_current = obj == current;
    }
    return first;
}
