#include <i18n.h>
#include "sonarView.h"
#include "hullBackground.h"
#include "gui/theme.h"
#include "main.h"
#include "playerInfo.h"
#include "gameGlobalInfo.h"
#include "seabed.h"
#include "sonarContact.h"
#include "vectorUtils.h"
#include "resources.h"
#include "graphics/image.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include "spaceObjects/playerSpaceship.h"
#include "spaceObjects/spaceStation.h"
#include "spaceObjects/asteroid.h"
#include "spaceObjects/artifact.h"
#include "spaceObjects/mine.h"
#include "spaceObjects/supplyDrop.h"
#include "spaceObjects/scanProbe.h"
#include "passiveSonar.h"
#include "spaceObjects/missiles/missileWeapon.h"

static constexpr float engine_echo_interval = 0.2f; // seconds; each time, the engine's noise renews...
static constexpr float engine_echo_share = 0.25f;   // ...this part of the floor close by, so it seems to happen all the time
static constexpr float shimmer_rate = 4.0f;         // radians per second, for each grain within reach of the engine's noise
static constexpr float shimmer_depth = 0.35f;        // how much its strength changes next to the sub; nothing at the edge
static constexpr int32_t rings_per_ping = 200000;   // numbers kept free for engine echoes after each ping: 11 hours
static constexpr float sound_speed = 5000.0f;       // world units per second the ping ring travels
static constexpr float scanline_spacing = 3.0f;     // pixels between CRT scanlines
static constexpr float position_error = 0.03f;      // echo offset as a fraction of its distance: sonar is never exact
// Contacts count as mid-water for the seabed picture, so their detached shadows land inside the scope
// (at the sub's own depth they would fall far beyond it). Purely visual; the game stays one 2D plane.
static constexpr float contact_height = 0.42f;      // seabed heights, in seabedSonarReturns
static constexpr float terrain_pixels_per_bin = 2.6f; // seabed sample spacing on screen: fine speckle, bounded count
static constexpr float terrain_min_cell = 1.5f;     // pixels, the smallest seabed sample
// Smallest sizes on screen, so a contact keeps its shape on the longest range.
static constexpr float blob_min_size = 8.0f;            // pixels, half of anything without a picture
static constexpr float torpedo_size = 26.0f;            // pixels, at every range
static constexpr float dark_edge = 2.0f;                // pixels around a contact
static constexpr float selected_edge = 4.0f;            // pixels, the outside of the white edge
static constexpr float target_marker_min_size = 48.0f;  // pixels, as on EE's own radar
static constexpr float tap_reach = 30.0f;               // pixels between a tap and the contact it marks
static constexpr float creature_height = 0.2f;      // creatures swim near the floor, so their shadows fall close behind them
static constexpr int shadow_grid = 12;              // a radar trace casts its shadow as at most 12 x 12 discs...
static constexpr int picture_grid = 32;             // ...and is drawn finer, so a sub's fins can be told from a whale's
static constexpr float shape_threshold = 0.08f;     // darker cells are empty water
static constexpr float shape_thickness = 0.35f;     // a white cell's half height, as a fraction of the object's radius
static constexpr float speckle_gaps = 0.2f;         // part of a shape that stays dark, so it reads as an echo and not as an icon
static constexpr float creature_speckle_budget = 5000.0f; // speckles per echo, so a big one up close stays cheap
static constexpr float swim_amplitude = 0.4f;       // sideways tail swing at full speed, as a fraction of the radius
static constexpr float swim_full_speed = 50.0f;     // world units per second at which the swing is full
static constexpr float swim_rate = 1.5f;            // radians per second of the wave when barely moving...
static constexpr float swim_rate_per_speed = 0.05f; // ...plus this per unit of speed
static constexpr float swim_wavenumber = 4.0f;      // radians of wave along the body, head to tail
// Kraken arms: the arm tips are ships of their own (scripts/creatures.lua); the sonar draws the arm between.
static constexpr float arm_curl = 0.15f;            // the arm bows sideways by up to this fraction of its length
static constexpr int arm_disc_limit = 24;           // discs per arm, overlapping so the arm reads as one band

static constexpr float torpedo_warning_range = 2500.0f; // an incoming torpedo is heard this close: 25 s for a large one
// Passive sonar markers on the rim.
static constexpr float heard_distance_step = 500.0f;     // passive sonar only guesses the distance
static constexpr float heard_near = 1000.0f;         // closer than this, hull to hull, the distance goes by...
static constexpr float heard_near_step = 100.0f;
static constexpr float heard_text_spacing = 7.0f;        // degrees between two gauges, so they don't overlap
static constexpr float gauge_size = 54.0f;               // pixels, the shadow around it included

static constexpr float discharge_flash_time = 1.0f; // seconds the electrified hull's ring glows

// Scope colours per station: red-amber like a JW Fisher scanning sonar for Sonar and the main screen,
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
// The own torpedoes and the electrified hull: white and cyan, apart from the seabed.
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

// The own torpedoes are plotted live (drawOwnTorpedoes), so a ping doesn't mark them a second time.
static bool isOwnTorpedo(P<SpaceObject> obj)
{
    P<MissileWeapon> missile = obj;
    return missile && my_spaceship && missile->owner_id == my_spaceship->getMultiplayerId();
}

static bool returnsEcho(P<SpaceObject> obj)
{
    if (isOwnTorpedo(obj))
        return false;
    return P<SpaceShip>(obj) || P<SpaceStation>(obj) || P<Asteroid>(obj) || P<Artifact>(obj)
        || P<Mine>(obj) || P<SupplyDrop>(obj) || P<ScanProbe>(obj) || P<MissileWeapon>(obj);
}

// The look comes from the template's radar trace, so a new template in Lua can reuse one.
static EEchoLook echoLook(P<SpaceObject> obj)
{
    string trace = sonarTrace(obj);
    if (trace.find("radar/creature_fish") == 0)
        return EEchoLook::Fish;
    if (trace.find("radar/creature_leviathan") == 0)
        return EEchoLook::Leviathan;
    if (trace.find("radar/creature_tentacle") == 0)
        return EEchoLook::Tentacle;
    return trace == "" ? EEchoLook::Dot : EEchoLook::Plain;
}

// A radar trace sampled into a coarse grid: the object's top-down shape. Brightness (luminance times alpha, so
// white-on-transparent and white-on-black both work) is body thickness: white thick, grey a thin fin, black none.
class ShapeCell
{
public:
    glm::vec2 local;    // -1..1 across the image; x is forward (traces point right), y is to the right of it
    float size;         // cell width in the same units
    float thickness;    // 0..1
};

// Loaded once per path and grid; an image that is missing or empty gives no cells, and the caller falls back to one sphere.
static const std::vector<ShapeCell>& traceShape(const string& path, int max_grid)
{
    static std::map<std::pair<string, int>, std::vector<ShapeCell>> cache;
    const std::pair<string, int> key(path, max_grid);
    auto found = cache.find(key);
    if (found != cache.end())
        return found->second;
    std::vector<ShapeCell>& cells = cache[key];
    sp::Image image;
    P<ResourceStream> stream = getResourceStream(path);
    if (!stream || !image.loadFromStream(stream))
        return cells;
    glm::ivec2 size = image.getSize();
    int grid = std::min(max_grid, std::min(size.x, size.y));
    if (grid <= 0)
        return cells;
    const glm::u8vec4* pixels = image.getPtr();
    for(int cell_y = 0; cell_y < grid; cell_y++)
    {
        for(int cell_x = 0; cell_x < grid; cell_x++)
        {
            float sum = 0.0f;
            int count = 0;
            for(int y = cell_y * size.y / grid; y < (cell_y + 1) * size.y / grid; y++)
            {
                for(int x = cell_x * size.x / grid; x < (cell_x + 1) * size.x / grid; x++)
                {
                    glm::u8vec4 pixel = pixels[size_t(y * size.x + x)];
                    float luminance = (0.299f * pixel.r + 0.587f * pixel.g + 0.114f * pixel.b) / 255.0f;
                    sum += luminance * pixel.a / 255.0f;
                    count++;
                }
            }
            float thickness = count > 0 ? sum / float(count) : 0.0f;
            if (thickness < shape_threshold)
                continue;
            glm::vec2 local((float(cell_x) + 0.5f) / float(grid) * 2.0f - 1.0f, (float(cell_y) + 0.5f) / float(grid) * 2.0f - 1.0f);
            cells.push_back(ShapeCell{local, 2.0f / float(grid), thickness});
        }
    }
    return cells;
}

// The shape as discs in the world, turned to the heading and scaled so the image spans the object's diameter.
// A swimming creature's body bends in a wave running from head to tail (swimWave), frozen at the ping.
static void shapeDiscs(const std::vector<ShapeCell>& shape, glm::vec2 position, float rotation, float radius, float height,
    bool echoes, glm::vec2 wave, std::vector<SeabedObject>& discs)
{
    glm::vec2 forward = vec2FromAngle(rotation);
    glm::vec2 right = vec2FromAngle(rotation + 90.0f);
    for(size_t index = 0; index < shape.size(); index++)
    {
        const ShapeCell& cell = shape[index];
        glm::vec2 local = cell.local;
        float from_head = (1.0f - local.x) * 0.5f;     // 0 at the head (right edge of the image), 1 at the tail
        local.y += wave.y * from_head * std::sin(wave.x - swim_wavenumber * from_head);
        glm::vec2 center = position + (forward * local.x + right * local.y) * radius;
        // The disc covers its square cell; its height follows the cell's brightness.
        discs.push_back(SeabedObject{center, cell.size * radius * 0.71f, height, echoes, cell.thickness * radius * shape_thickness});
    }
}

// The swim wave at this moment: x is its phase, y its amplitude (as a fraction of the radius). Both grow with speed,
// so a creature that stops or freezes lies straight, and each ping catches a swimmer in another bend.
static glm::vec2 swimWave(P<SpaceObject> obj, float now)
{
    float speed = glm::length(obj->getVelocity());
    return glm::vec2(now * (swim_rate + speed * swim_rate_per_speed), std::min(speed / swim_full_speed, 1.0f) * swim_amplitude);
}

// An echo's position error, fixed by its seed (object id and ping count): sonar is never exact.
static glm::vec2 echoError(uint32_t seed, float distance)
{
    return glm::vec2(noise(seed, 100) - 0.5f, noise(seed, 101) - 0.5f) * distance * position_error;
}

// Engine echoes share the seed of the ping before them, so a contact's grain and error don't jump each time.
static uint32_t echoSeed(P<SpaceObject> obj, int32_t ring_number)
{
    return uint32_t(obj->getMultiplayerId()) * 31u + uint32_t(ring_number / rings_per_ping);
}

// Where a kraken's arms grow: the front of its head in creature_kraken.png.
static glm::vec2 krakenMouth(glm::vec2 position, float heading, float radius)
{
    return position + vec2FromAngle(heading) * radius * kraken_mouth;
}

// A kraken arm as a chain of discs from the front of the head (krakenMouth) to the far end of the tip object. It tapers,
// bows by a curl fixed by the seed, and bends in the tip's swim wave; its ends stay put. Shadow and picture both use it.
static void armDiscs(glm::vec2 start, float body_radius, glm::vec2 tip, float tip_radius, uint32_t seed, glm::vec2 wave,
    std::vector<SeabedObject>& discs)
{
    float length = glm::length(tip - start);
    if (length < tip_radius)
        return;
    glm::vec2 along = (tip - start) / length;
    length += tip_radius;
    glm::vec2 side(-along.y, along.x);
    float curl = (noise(seed, 200) * 2.0f - 1.0f) * arm_curl * length;
    float base_size = body_radius * 0.16f;
    float tip_size = tip_radius * 0.25f;
    int count = std::clamp(int(length / ((base_size + tip_size) * 0.4f)), 2, arm_disc_limit);
    for(int index = 0; index < count; index++)
    {
        float t = float(index) / float(count - 1);     // 0 at the body, 1 at the tip
        float bend = (curl + wave.y * tip_radius * 2.0f * std::sin(wave.x - swim_wavenumber * (1.0f - t))) * 4.0f * t * (1.0f - t);
        float thickness = 0.9f - 0.45f * t;
        discs.push_back(SeabedObject{start + along * length * t + side * bend, base_size + (tip_size - base_size) * t,
            creature_height, false, thickness * tip_radius * shape_thickness});
    }
}

GuiSonarView::GuiSonarView(GuiContainer* owner, string id)
: GuiElement(owner, id), last_ping_count(-1), show_bearing_labels(true)
{
}

string headingText(float heading)
{
    return string(float(std::lround(heading * 10.0f) % 3600) / 10.0f, 1);
}

GuiPingButton::GuiPingButton(GuiContainer* owner, const string& id)
: GuiButton(owner, id, tr("sonar", "Ping"), []() {
    if (my_spaceship)
        my_spaceship->commandSonarPing();
})
{
}

void GuiPingButton::onDraw(sp::RenderTarget& renderer)
{
    int seconds = my_spaceship ? int(std::ceil(my_spaceship->getSonarPingCooldown())) : 0;
    setEnable(seconds == 0);
    setText(seconds == 0 ? tr("sonar", "Ping") : tr("sonar", "Ping ({seconds})").format({{"seconds", string(seconds)}}));
    GuiButton::onDraw(renderer);
}

GuiSelector* createSonarRangeSelector(GuiContainer* owner, const string& id, GuiEntryList::func_t callback)
{
    GuiSelector* selector = new GuiSelector(owner, id, callback);
    selector->addEntry(tr("sonar", "Detailed"), string(int(SpaceShip::sonar_detail)));
    selector->addEntry(tr("sonar", "Wide"), string(int(SpaceShip::sonar_wide)));
    selector->setSelectionIndex(1);
    return selector;
}

GuiContactLegend::GuiContactLegend(GuiContainer* owner)
: GuiElement(owner, "CONTACT_LEGEND")
{
    setPosition(20, 8, sp::Alignment::TopLeft)->setSize(240, 74);
}

void GuiContactLegend::onDraw(sp::RenderTarget& renderer)
{
    const glm::vec2 bolts(24.0f, 7.0f);    // room for the bolts in the corners of the plate
    const glm::vec2 cell((rect.size.x - bolts.x * 2.0f) / 2.0f, (rect.size.y - bolts.y * 2.0f) / 3.0f);
    const auto& plate = theme->getStyle("panel")->get(State::Normal);
    renderer.drawStretchedHV(rect, plate.size, plate.texture, plate.color);
    int index = 0;
    for(EContactClass contact_type : contact_types)
    {
        glm::vec2 corner = rect.position + bolts + glm::vec2(float(index % 2), float(index / 2)) * cell;
        glm::vec2 lamp = corner + glm::vec2(10.0f, cell.y / 2.0f);
        renderer.drawSprite("gui/widget/rimGauge.png", lamp, 21.0f, steelColor());
        renderer.drawSprite("gui/widget/lamp.png", lamp, 15.0f, contactColor(contact_type));
        renderer.drawText(sp::Rect(corner.x + 26.0f, corner.y, cell.x - 26.0f, cell.y), contactClassName(contact_type),
            sp::Alignment::CenterLeft, 16, main_font, glm::u8vec4(255, 255, 255, 255));
        index++;
    }
}

float GuiSonarView::getRange()
{
    if (view_range > 0.0f || !my_spaceship)
        return view_range;
    return show_memory ? my_spaceship->getSonarRange() : my_spaceship->getSonarPingRange();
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
    float radius = std::min(rect.size.x, rect.size.y) / 2.0f - 4.0f;
    if (show_bearing_labels)    // the numbers are on the steel ring
        radius /= bezel_width;
    if (radius <= 0.0f)
        return;

    renderer.fillCircle(center, radius, scope_palettes[int(palette)].background);
    // Another sub, or a script swapped the whole seabed: what is left of the old picture would end in a hard edge.
    const int32_t seabed = gameGlobalInfo ? gameGlobalInfo->seabed_seed : 0;
    if (my_spaceship && (scope_ship != my_spaceship || scope_seabed != seabed))
    {
        scope_ship = my_spaceship;
        scope_seabed = seabed;
        terrain.clear();
        echoes.clear();
        last_ping_count = -1;
        rings.clear();
        marked = nullptr;
        memory = SonarMemoryLayer();
        last_discharge_count = -1;
    }
    if (my_spaceship)
    {
        updatePings(radius);
        float range = getRange();
        shown_radius = radius;
        shown_scale = radius / range;
        if (!show_memory)
        {
            drawTerrain(renderer, terrain, my_spaceship->getPosition(), center, shown_scale, radius, 1.0f);
        }else{
            memory.update(engine->getElapsedTime(), range);
            memory.drawFloor(renderer, center, radius / range, radius);
            memory.drawCover(renderer, center, radius / range, radius);
        }
        if (!show_memory)
            drawEchoes(renderer, center, shown_scale, radius);
        drawOwnTorpedoes(renderer, center, radius / range, radius);
        drawHullDischarge(renderer, center, radius / range, radius);
        for(const Ring& ring : rings)
        {
            if (!ring.is_engine_echo)
                drawPingRing(renderer, center, ring.distance * radius / range, radius);
        }
    }
    drawBezel(renderer, center, radius, scope_palettes[int(palette)].phosphor);
    drawScope(renderer, center, radius);
    drawCrtEffects(renderer, center, radius);
    drawHeard(renderer, center, radius);
    if (is_pressed)
        drawPressedHeading(renderer, center);
    if (my_spaceship && show_memory)
        memory.draw(renderer, center, shown_scale, radius, engine->getElapsedTime());
    if (my_spaceship)
        drawIncomingTorpedoes(renderer, center, radius);
}

// Live, unlike echoes: the crew launched it, so their computer plots where it is and where it will run.
void GuiSonarView::drawOwnTorpedoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius)
{
    glm::vec2 origin = my_spaceship->getPosition();
    foreach(SpaceObject, obj, space_object_list)
    {
        P<MissileWeapon> missile = obj;
        if (!isOwnTorpedo(obj))
            continue;
        glm::vec2 position = center + (missile->getPosition() - origin) * scale;
        if (glm::length(position - center) > radius - 10.0f)
            continue;
        std::vector<glm::vec2> course = missile->plotCourse();
        for(size_t point = 1; point < course.size(); point++)
        {
            glm::vec2 from = center + (course[point - 1] - origin) * scale;
            glm::vec2 to = center + (course[point] - origin) * scale;
            if (glm::length(to - center) > radius)
                break;
            if (point % 2)  // dashes: one second run, one second gap
                renderer.drawLine(from, to, glm::u8vec4(echo_halo.r, echo_halo.g, echo_halo.b, 200));
        }
        renderer.drawCircleOutline(position, 12.0f, 2.0f, echo_halo);
        renderer.drawRotatedSprite("radar/missile.png", position, 24.0f, missile->getRotation(), echo_core);
    }
}

// Passive hearing gives an incoming torpedo's bearing, so the crew can turn broadside and dodge it.
void GuiSonarView::drawIncomingTorpedoes(sp::RenderTarget& renderer, glm::vec2 center, float radius)
{
    bool lit = std::fmod(engine->getElapsedTime(), 0.5f) < 0.35f;
    foreach(SpaceObject, obj, space_object_list)
    {
        P<MissileWeapon> missile = obj;
        if (!missile || isOwnTorpedo(obj) || missile->target_id != my_spaceship->getMultiplayerId())
            continue;
        glm::vec2 offset = missile->getPosition() - my_spaceship->getPosition();
        float distance = glm::length(offset);
        if (distance > torpedo_warning_range || distance < 1.0f || !lit)
            continue;
        glm::vec2 direction = offset / distance;
        glm::vec2 side(-direction.y, direction.x);
        glm::vec2 tip = center + direction * (radius - 50.0f);
        const glm::u8vec4 alarm(255, 40, 40, 255);
        renderer.drawTriangleStrip({tip, tip + direction * 40.0f + side * 20.0f, tip + direction * 40.0f - side * 20.0f}, alarm);
        glm::vec2 label = center + direction * (radius - 75.0f);
        int bearing = int(std::lround(vec2ToAngle(offset) + 450.0f)) % 360;
        string text = show_numbers ? string(tr("sonar", "TORPEDO {bearing}").format({{"bearing", string(bearing)}})) : tr("sonar", "TORPEDO");
        renderer.drawText(sp::Rect(label.x, label.y, 0, 0), text, sp::Alignment::Center, 22, bold_font, alarm);
    }
}

// A thin ring shows the electrified hull's torpedo reach while the capacitor is full; it flashes on discharge.
void GuiSonarView::drawHullDischarge(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius)
{
    float now = engine->getElapsedTime();
    int32_t count = my_spaceship->getHullDischargeCount();
    if (last_discharge_count >= 0 && count != last_discharge_count)
        discharge_time = now;
    last_discharge_count = count;

    float ring = std::min(PlayerSpaceship::hull_discharge_range * scale, radius);
    if (my_spaceship->getHullCharge() >= 1.0f)
        renderer.drawCircleOutline(center, ring, 1.5f, glm::u8vec4(echo_halo.r, echo_halo.g, echo_halo.b, 120));
    float fade = 1.0f - (now - discharge_time) / discharge_flash_time;
    if (fade > 0.0f)
    {
        renderer.fillCircle(center, ring, glm::u8vec4(echo_halo.r, echo_halo.g, echo_halo.b, uint8_t(120 * fade)));
        renderer.drawCircleOutline(center, ring, 4.0f, glm::u8vec4(255, 255, 255, uint8_t(255 * fade)));
    }
}

void GuiSonarView::drawPingRing(sp::RenderTarget& renderer, glm::vec2 center, float ring, float radius)
{
    if (ring > radius)
        return;     // zoomed in on a longer ping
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

// Engine echoes come between the pings, and every new ring needs a higher number than the ones before.
int32_t GuiSonarView::ringNumber() const
{
    return last_ping_count * rings_per_ping + std::min(engine_echoes, rings_per_ping - 1);
}

void GuiSonarView::updatePings(float radius)
{
    float now = engine->getElapsedTime();
    if (my_spaceship->getSonarPingCount() != last_ping_count)
    {
        // The first frame only syncs the counter, so opening a station does not replay an old ping.
        bool is_new = last_ping_count >= 0;
        last_ping_count = my_spaceship->getSonarPingCount();
        engine_echoes = 0;
        if (is_new)
        {
            rings.push_back(Ring{ringNumber(), now, my_spaceship->getSonarPingRange()});
            if (show_memory)
                memory.ping(ringNumber(), my_spaceship->getPosition(), rings.back().range);
            else
                sampleTerrain(rings.back(), my_spaceship->getPosition(), radius);
        }
    }
    if (engine_echoes_shown && now >= next_engine_echo)
    {
        next_engine_echo = now + engine_echo_interval;
        engine_reach = passiveEchoReach(glm::length(my_spaceship->getVelocity()));
        if (engine_reach <= my_spaceship->getRadius())
            engine_reach = 0.0f;
        if (engine_reach > 0.0f)
        {
            engine_echoes++;
            rings.push_back(Ring{ringNumber(), now - engine_reach / sound_speed, engine_reach});    // done at once
            rings.back().is_engine_echo = true;
            sampleTerrain(rings.back(), my_spaceship->getPosition(), radius);
        }
    }
    for(Ring& ring : rings)
        moveRing(ring, now);
    rings.erase(std::remove_if(rings.begin(), rings.end(), [](const Ring& ring) { return ring.distance >= ring.range; }), rings.end());
}

// Shows what the ring passed since the latest frame.
void GuiSonarView::moveRing(Ring& ring, float now)
{
    const float reached = std::min((now - ring.start_time) * sound_speed, ring.range);
    glm::vec2 origin = my_spaceship->getPosition();
    if (show_memory)
        memory.ringPassed(ring.number, origin, ring.distance, reached, ring.start_time);
    foreach(SpaceObject, obj, space_object_list)
    {
        if (obj == my_spaceship || !returnsEcho(obj))
            continue;
        float distance = glm::length(obj->getPosition() - origin);
        // The engine's noise already bounces off the near side of something large.
        const float first_echo = ring.is_engine_echo ? std::max(distance - obj->getRadius(), 1.0f) : distance;
        if (first_echo > ring.distance && first_echo <= reached)
        {
            if (!sonarSees(origin, obj->getPosition(), obj->getRadius()))
                continue;
            uint32_t seed = echoSeed(obj, ring.number);
            glm::vec2 error = echoError(seed, distance);
            if (show_memory)
            {
                memory.echo(obj, obj->getPosition() + error, ring.start_time);
                continue;
            }
            EEchoLook look = echoLook(obj);
            auto wave = ring.swim_waves.find(obj->getMultiplayerId());    // the bend its shadow was cast with
            glm::vec2 swim = wave != ring.swim_waves.end() ? wave->second : glm::vec2(0.0f, 0.0f);
            auto markOf = [this](P<SpaceObject> contact) {
                return std::find_if(echoes.begin(), echoes.end(), [&contact](const Echo& old) { return old.object == contact; });
            };
            Echo echo{obj, obj->getPosition() + error, obj->getRadius(), ring.start_time, seed, EContactClass::Undiscovered, look,
                contactHeading(obj), sonarTrace(obj), swim, {}, {}};
            P<SpaceObject> body;
            if (look == EEchoLook::Tentacle)
                body = krakenBodyFor(obj);
            if (body)
            {
                // The arm runs from where the body's own echo lands (its error, too) to this tip, so it stays attached.
                glm::vec2 mouth = krakenMouth(body->getPosition() + echoError(echoSeed(body, ring.number), glm::length(body->getPosition() - origin)),
                    body->getRotation(), body->getRadius());
                auto body_mark = markOf(body);
                if (ring.is_engine_echo && body_mark != echoes.end())
                    mouth = krakenMouth(body_mark->position, body_mark->heading, body_mark->radius);
                armDiscs(mouth, body->getRadius(), echo.position, obj->getRadius(), seed, swim, echo.arm);
            }
            auto mark = markOf(obj);
            if (ring.is_engine_echo)
            {
                // Shows what is within reach, and what Sonar saw of this contact before while following it.
                const std::vector<SeabedObject> discs = echoDiscs(echo);
                const bool is_followed = mark != echoes.end() && glm::distance(mark->position, echo.position) < obj->getRadius();
                bool in_reach = false;
                for(size_t index = 0; index < discs.size(); index++)
                {
                    const bool is_lit = glm::distance(discs[index].position, origin) <= ring.range;
                    in_reach = in_reach || is_lit;
                    // An arm's number of discs changes with its length.
                    echo.seen.push_back(is_lit || (is_followed && (mark->seen.empty() || mark->seen[index * mark->seen.size() / discs.size()])));
                }
                if (!in_reach)
                    continue;
            }
            // A contact that answers again has one mark: the newest.
            if (mark != echoes.end())
                echoes.erase(mark);
            echoes.push_back(echo);
        }
    }
    if (!show_memory)
        sweepOldMarks(ring, origin, reached);
    ring.distance = reached;
}

// A mark stays until a newer ping's ring sweeps its spot: in range, and with no rock between.
void GuiSonarView::sweepOldMarks(const Ring& ring, glm::vec2 origin, float to)
{
    terrain.sweep(uint32_t(ring.number), to);
    echoes.erase(std::remove_if(echoes.begin(), echoes.end(), [&ring, origin, to](const Echo& echo) {
        float distance = glm::length(echo.position - origin);
        return echo.time < ring.start_time && distance > ring.distance && distance <= to && sonarSees(origin, echo.position, 0.0f);
    }), echoes.end());
}

// Sample spacing follows the scope's size on screen, so a small scope costs less.
static int terrainBins(float radius)
{
    return std::clamp(int(radius / terrain_pixels_per_bin), 40, 200);
}

void GuiSonarView::sampleTerrain(Ring& ring, glm::vec2 origin, float radius)
{
    if (!gameGlobalInfo)
        return;
    // Contacts go into the same ping, so they cast a shadow among the rocks.
    // Anything with a radar trace takes that image's shape (traceShape), as a shadow only: drawShape paints the body on
    // top. Anything else is one sphere.
    // Everything a creature shows is decided now and stays frozen until the next ping.
    std::vector<SeabedObject> objects;
    foreach(SpaceObject, obj, space_object_list)
    {
        if (obj == my_spaceship || !returnsEcho(obj) || glm::length(obj->getPosition() - origin) > ring.range + obj->getRadius())
            continue;
        EEchoLook look = echoLook(obj);
        bool swims = sonarTrace(obj).find("radar/creature_") == 0
            && sonarTrace(obj).find("radar/creature_whale") != 0;   // a whale stays straight: it has to pass for a sub
        if (swims)
            ring.swim_waves[obj->getMultiplayerId()] = swimWave(obj, ring.start_time);
        if (look == EEchoLook::Fish)
            continue;   // a school is too loose to cast a shadow
        P<SpaceObject> body;
        if (look == EEchoLook::Tentacle)
            body = krakenBodyFor(obj);
        const size_t before_arm = objects.size();
        if (body)   // the arm's shadow; the seed is the one its echo gets when the ring passes (moveRing)
            armDiscs(krakenMouth(body->getPosition(), body->getRotation(), body->getRadius()), body->getRadius(), obj->getPosition(), obj->getRadius(),
                echoSeed(obj, ring.number), ring.swim_waves[obj->getMultiplayerId()], objects);
        if (objects.size() > before_arm)
            continue;   // up to and including its tip
        P<ShipTemplateBasedObject> traced = obj;
        const std::vector<ShapeCell>* shape = traced ? &traceShape(sonarTrace(obj), shadow_grid) : nullptr;
        if (shape && !shape->empty())
        {
            shapeDiscs(*shape, obj->getPosition(), contactHeading(obj), obj->getRadius(), swims ? creature_height : contact_height,
                false, swims ? ring.swim_waves[obj->getMultiplayerId()] : glm::vec2(0.0f, 0.0f), objects);
        }else{
            objects.push_back(SeabedObject{obj->getPosition(), obj->getRadius(), contact_height});
        }
    }
    int bins = terrainBins(radius);
    if (ring.is_engine_echo)    // as rough as a Wide ping
    {
        const float bin_size = SpaceShip::sonar_wide / float(bins);
        bins = std::max(1, int(ring.range / bin_size));
        ring.range = float(bins) * bin_size;
    }
    terrain.ping(uint32_t(ring.number), gameGlobalInfo->seabed_seed, gameGlobalInfo->seabed_features, origin, ring.range, bins, objects,
        ring.is_engine_echo ? engine_echo_share : 1.0f);
}

void GuiSonarView::drawTerrain(sp::RenderTarget& renderer, const SonarTerrain& picture, glm::vec2 origin, glm::vec2 center, float scale, float radius, float zoom)
{
    const float now = engine->getElapsedTime();
    const bool is_live = &picture == &terrain;
    auto shimmer = [this, origin, now, is_live](const SonarTerrain::Sample& sample) {
        const float distance = glm::length(sample.position - origin);
        if (!is_live || distance >= engine_reach)
            return 1.0f;
        const float phase = noise(sample.ping, uint32_t(sample.bin) * 4096u + uint32_t(sample.ray)) * 6.2831853f;
        return 1.0f + shimmer_depth * (1.0f - distance / engine_reach) * std::sin(now * shimmer_rate + phase);
    };
    auto drawSample = [this, &renderer, center, scale, radius, origin](glm::vec2 world, float strength, float size) {
        float cell = std::max(size * scale, terrain_min_cell);
        glm::vec2 position = center + (world - origin) * scale;
        if (glm::length(position - center) <= radius - cell * 0.5f)
            renderer.fillRect(sp::Rect(position.x - cell * 0.5f, position.y - cell * 0.5f, cell, cell), seabedReturnColor(strength, palette));
    };
    const float grain = shown_radius / float(terrainBins(shown_radius)) * zoom;
    for(const auto& layer : picture.getShown())
    {
        // A layer finer than this range's own pings is thinned to their grain, so its edge doesn't show.
        const int times = std::max(1, int(std::lround(grain / (layer.first * scale))));
        for(const SonarTerrain::Sample& sample : layer.second)
        {
            if (sample.inGrid(times))
                drawSample(sample.position, sample.strength * shimmer(sample), sample.size * float(times));
        }
    }
}

// Moves the two ends of a kraken's arm, and what is between them in proportion, so it stays attached.
static void stretchArm(std::vector<SeabedObject>& arm, glm::vec2 root_moved, glm::vec2 tip_moved)
{
    for(size_t index = 0; index < arm.size(); index++)
        arm[index].position += glm::mix(root_moved, tip_moved, float(index) / float(arm.size() - 1));   // armDiscs makes at least 2
}

// What the hull touches is felt, so its picture moves along without a ping.
void GuiSonarView::followTouched(Echo& echo)
{
    const float touching = 8.0f;
    if (!echo.object || glm::distance(echo.object->getPosition(), my_spaceship->getPosition()) > echo.object->getRadius() + my_spaceship->getRadius() + touching)
        return;
    float gap = echo.object->getGapTo(my_spaceship);
    if (gap <= 0.0f || gap > touching)      // 0: it passes over or under the sub
        return;
    const glm::vec2 old_mouth = krakenMouth(echo.position, echo.heading, echo.radius);
    const glm::vec2 moved = echo.object->getPosition() - echo.position;
    echo.position += moved;
    echo.heading = contactHeading(echo.object);
    stretchArm(echo.arm, glm::vec2(0.0f, 0.0f), moved);
    // When it is a kraken's body, the roots of its arms come along.
    for(Echo& other : echoes)
    {
        if (other.object && !other.arm.empty() && krakenBodyFor(other.object) == echo.object)
            stretchArm(other.arm, krakenMouth(echo.position, echo.heading, echo.radius) - old_mouth, glm::vec2(0.0f, 0.0f));
    }
}

// A contact's type only shows as its colour; one that Sonar hasn't identified looks like rock. The one Sonar picked
// gets a thin white edge once it is identified; until then, and for what Weapons aims at, EE's target marker.
void GuiSonarView::drawEchoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius)
{
    glm::vec2 origin = my_spaceship->getPosition();
    P<SpaceObject> target = show_target ? my_spaceship->getTarget() : P<SpaceObject>();
    for(Echo& echo : echoes)
    {
        followTouched(echo);
        if (echo.object)    // a destroyed contact keeps its last type until a ping sweeps the spot
            echo.contact_class = contactClass(echo.object);
        glm::vec2 position = center + (echo.position - origin) * scale;
        if (glm::length(position - center) > radius)
            continue;
        bool is_selected = echo.object && marked && contactOwner(echo.object) == contactOwner(marked);
        const bool show_edge = is_selected && echo.contact_class != EContactClass::Undiscovered;
        glm::u8vec4 color = contactColor(echo.contact_class);
        float size = std::max(echo.radius * scale, blob_min_size);
        if (echo.look != EEchoLook::Dot || echo.contact_class == EContactClass::Undiscovered)
        {
            // An arm keeps its true scale, so it stays attached to the body.
            if (echo.look != EEchoLook::Dot)
                size = echo.arm.empty() ? contactPixels(echo.radius, scale) : echo.radius * scale;
            float shape_scale = size / echo.radius;
            drawShape(renderer, echo, position, center, shape_scale, radius, color, show_edge);
        }else if (echo.contact_class == EContactClass::Torpedo)
        {
            size = torpedo_size * 0.5f;
            if (is_selected)
                renderer.fillCircle(position, size + selected_edge, glm::u8vec4(255, 255, 255, 255));
            renderer.fillCircle(position, size + dark_edge, glm::u8vec4(0, 0, 0, 255));
            renderer.drawRotatedSprite("radar/missile.png", position, torpedo_size, echo.heading, color);
        }else{
            if (is_selected)
                renderer.fillCircle(position, size + selected_edge, glm::u8vec4(255, 255, 255, 255));
            renderer.fillCircle(position, size + dark_edge, glm::u8vec4(0, 0, 0, 255));
            renderer.fillCircle(position, size, color);
        }
        if (show_mine_rings && echo.contact_class == EContactClass::Mine && P<Mine>(echo.object))
            renderer.drawCircleOutline(position, Mine::trigger_range * scale, 2.0f, glm::u8vec4(255, 60, 60, 255));
        if ((target && echo.object == target) || (is_selected && !show_edge && !isKrakenArm(echo.object)))
            renderer.drawSprite("redicule.png", position, std::max(target_marker_min_size, size * 2.5f));
        string name = echo.object ? my_spaceship->getSonarName(echo.object->getMultiplayerId()) : string("");
        if (name != "")
            drawContactLabel(renderer, position + glm::vec2(0.0f, size + 14.0f), name, 18, bold_font, color);
    }
}

P<SpaceObject> GuiSonarView::contactAt(glm::vec2 position, float max_range)
{
    P<SpaceObject> closest;
    float closest_center = 0.0f;
    for(const Echo& echo : echoes)
    {
        if (!echo.object || (show_target && !echo.object->canBeTargetedBy(my_spaceship)))
            continue;
        float distance = std::numeric_limits<float>::max();
        for(const SeabedObject& disc : echoDiscs(echo))
            distance = std::min(distance, std::max(0.0f, glm::distance(disc.position, position) - disc.radius));
        float center = glm::distance(echo.position, position);
        // Where pictures overlap, the one whose centre is nearest: a small contact on top of a big one can be picked too.
        if (distance >= max_range && (distance > 0.0f || (closest && center >= closest_center)))
            continue;
        closest = echo.object;
        max_range = distance;
        closest_center = center;
    }
    return closest;
}

P<SpaceObject> GuiSonarView::nextTarget(P<SpaceObject> current, bool hostile_only)
{
    P<SpaceObject> first;
    bool passed_current = false;
    for(const Echo& echo : echoes)
    {
        P<SpaceObject> obj = echo.object;
        if (!obj || isKrakenArm(obj) || !obj->canBeTargetedBy(my_spaceship)
            || (hostile_only && contactClass(obj) != EContactClass::Hostile))
            continue;
        if (passed_current)
            return obj;
        if (!first)
            first = obj;
        passed_current = obj == current;
    }
    return first;
}

P<SpaceObject> GuiSonarView::getMarked()
{
    for(const Echo& echo : echoes)
    {
        if (echo.object && contactOwner(echo.object) == marked)  // of a kraken, a ping may catch only an arm
            return marked;
    }
    return nullptr;
}

bool GuiSonarView::onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    if (!marking_enabled || !my_spaceship || glm::length(position - getCenterPoint()) > std::min(rect.size.x, rect.size.y) * 0.5f)
        return false;
    P<SpaceObject> contact;
    if (shown_scale > 0.0f)
        contact = contactAt(my_spaceship->getPosition() + (position - getCenterPoint()) / shown_scale, tap_reach / shown_scale);
    is_pressed = true;
    pressed = position;
    marked = contact ? contactOwner(contact) : nullptr;
    return true;
}

void GuiSonarView::onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id)
{
    pressed = position;
}

void GuiSonarView::onMouseUp(glm::vec2 position, sp::io::Pointer::ID id)
{
    is_pressed = false;
}

bool GuiSonarView::takeRegion()
{
    silhouette.clear();
    for(const Echo& echo : echoes)
    {
        if (!marked || !echo.object || contactOwner(echo.object) != marked)
            continue;
        silhouette.push_back(echo);     // a kraken has one more for each arm
    }
    region_echoes = echoes;
    region_terrain = terrain;
    return !silhouette.empty();
}

std::vector<SeabedObject> GuiSonarView::echoDiscs(const Echo& echo)
{
    std::vector<SeabedObject> discs = echo.arm;     // up to and including its tip
    if (discs.empty())
        shapeDiscs(traceShape(echo.trace, echo.look == EEchoLook::Fish ? shadow_grid : picture_grid), echo.position, echo.heading, echo.radius, creature_height, false, echo.swim, discs);
    if (discs.empty())
        discs.push_back(SeabedObject{echo.position, echo.radius, echo.radius * shape_thickness});
    if (echo.seen.empty())
        return discs;
    std::vector<SeabedObject> seen;
    for(size_t index = 0; index < discs.size(); index++)
    {
        if (echo.seen[index])
            seen.push_back(discs[index]);
    }
    return seen;
}

std::vector<SeabedObject> GuiSonarView::silhouetteDiscs()
{
    std::vector<SeabedObject> discs;
    for(const Echo& echo : silhouette)
    {
        std::vector<SeabedObject> part = echoDiscs(echo);
        discs.insert(discs.end(), part.begin(), part.end());
    }
    return discs;
}

void GuiSonarView::drawRegion(sp::RenderTarget& renderer, glm::vec2 center, glm::vec2 middle, float scale, float radius)
{
    const float zoom = scale / shown_scale;
    drawTerrain(renderer, region_terrain, middle, center, scale, radius, zoom);
    for(const Echo& echo : region_echoes)
        drawShape(renderer, echo, center + (echo.position - middle) * scale, center, scale, radius, contactColor(echo.contact_class), false, zoom);
}

void GuiSonarView::speckle(sp::RenderTarget& renderer, glm::vec2 position, glm::vec2 center, float radius, float strength, float alpha, glm::u8vec4 tint, float cell)
{
    if (glm::length(position - center) > radius - terrain_pixels_per_bin * 0.5f)
        return;     // stay inside the scope, like the seabed picture
    float light = 0.3f + 0.7f * std::clamp(strength, 0.0f, 1.0f);
    glm::u8vec4 color(uint8_t(tint.r * light), uint8_t(tint.g * light), uint8_t(tint.b * light), uint8_t(255.0f * std::clamp(alpha, 0.0f, 1.0f)));
    renderer.fillRect(sp::Rect(position.x - cell * 0.5f, position.y - cell * 0.5f, cell, cell), color);
}

// Contacts with a radar trace are drawn as speckle in their type's colour, shaped by that picture and their look.
// The echo's seed includes the ping count, so every ping draws a fresh pattern, and the kraken a new shape.
void GuiSonarView::drawShape(sp::RenderTarget& renderer, const Echo& echo, glm::vec2 position, glm::vec2 center, float scale, float radius, glm::u8vec4 color, bool is_selected, float zoom)
{
    const uint32_t seed = echo.seed;
    auto spread = [seed](uint32_t index) {   // -1..1, denser in the middle (sum of two uniform values)
        return noise(seed, index) + noise(seed, index + 7919u) - 1.0f;
    };
    // The body is the radar trace's shape (finer than the discs that cast its shadow), filled with speckle that is fixed by
    // the ping's seed, so it holds still until the next ping. Plain: the shape. Fish: a few bright sparks per fish.
    // Leviathan: soft, spilling past its outline (so it reads as something huge).
    const std::vector<SeabedObject> discs = echoDiscs(echo);
    auto drawEdge = [&](float width, glm::u8vec4 edge_color) {
        for(const SeabedObject& disc : discs)
        {
            glm::vec2 middle = position + (disc.position - echo.position) * scale;
            if (glm::length(middle - center) < radius - width)
                renderer.fillCircle(middle, disc.radius * scale + width, edge_color);
        }
    };
    if (is_selected)
    {
        drawEdge(selected_edge, glm::u8vec4(255, 255, 255, 255));
        drawEdge(dark_edge, glm::u8vec4(0, 0, 0, 255));
    }
    const bool soft = echo.look == EEchoLook::Leviathan;
    const bool sparks = echo.look == EEchoLook::Fish;
    const bool is_arm = !echo.arm.empty();     // sparser than the body: its discs overlap, and all arms meet at the mouth
    const float density = soft ? 0.25f : (is_arm ? 0.25f : (sparks ? 0.1f : 0.6f));
    // The grain of the seabed picture, or finer for a small echo, which would lose its shape.
    const float cell = is_arm ? terrain_pixels_per_bin * zoom : std::clamp(echo.radius * scale / zoom / 10.0f, 1.0f, terrain_pixels_per_bin) * zoom;
    auto discReach = [&](const SeabedObject& disc) { return std::max(disc.radius * scale, cell * 0.5f) * (soft ? 2.2f : 1.0f); };
    float wanted = 0.0f;
    for(const SeabedObject& disc : discs)
        wanted += discReach(disc) * discReach(disc) * 3.1416f / (cell * cell) * density;
    const float share = std::min(1.0f, creature_speckle_budget / wanted);
    for(size_t disc_index = 0; disc_index < discs.size(); disc_index++)
    {
        if (noise(seed, uint32_t(disc_index) + 500000u) < speckle_gaps)
            continue;
        const SeabedObject& disc = discs[disc_index];
        float thickness = is_arm ? 1.0f : disc.half_height / (echo.radius * shape_thickness);    // an arm has its body's colour
        glm::vec2 disc_center = position + (disc.position - echo.position) * scale;
        float reach = discReach(disc);
        int count = std::max(1, int(reach * reach * 3.1416f / (cell * cell) * density * share));
        for(int index = 0; index < count; index++)
        {
            uint32_t key = uint32_t(disc_index) * 1024u + uint32_t(index);
            float angle = noise(seed, key * 3u) * 6.2831853f;
            float distance = soft ? std::abs(spread(key * 3u + 1u)) : std::sqrt(noise(seed, key * 3u + 1u));   // soft: denser inside
            glm::vec2 point = disc_center + glm::vec2(std::cos(angle), std::sin(angle)) * distance * reach;
            float strength = sparks ? 0.8f + 0.2f * noise(seed, key * 3u + 2u)
                : (soft ? 0.3f : 0.4f) + (soft ? 0.5f : 0.6f) * thickness * (0.6f + 0.4f * noise(seed, key * 3u + 2u));
            float alpha = soft ? 1.0f - 0.7f * distance : 1.0f;
            if (echo.contact_class == EContactClass::Undiscovered)
                speckle(renderer, point, center, radius, 1.0f, alpha, seabedReturnColor(strength, palette), cell);
            else
                speckle(renderer, point, center, radius, strength, alpha, color, cell);
        }
    }
}

// A gauge on the steel ring for everything passive sonar hears: its pointer shows the bearing, its window a rough distance.
void GuiSonarView::drawHeard(sp::RenderTarget& renderer, glm::vec2 center, float radius)
{
    if (!my_spaceship)
        return;
    const glm::u8vec4 color = scope_palettes[int(palette)].ring;
    glm::vec2 origin = my_spaceship->getPosition();
    std::vector<std::pair<float, float>> marks;     // bearing, distance
    for(P<SpaceObject> obj : heard)
    {
        if (obj)
            marks.emplace_back(passiveBearing(origin, obj->getPosition()),
                obj->getGapTo(my_spaceship));
    }
    std::sort(marks.begin(), marks.end());
    heard_texts.clear();
    float text_bearing = -heard_text_spacing;
    for(const auto& mark : marks)
    {
        text_bearing = std::max(mark.first, text_bearing + heard_text_spacing);
        heard_texts.push_back(text_bearing);
        glm::vec2 gauge = center + vec2FromAngle(text_bearing - 90.0f) * radius * (1.0f + bezel_width) / 2.0f;
        // A gauge that had to make room still points at the true bearing.
        glm::vec2 tip = center + vec2FromAngle(mark.first - 90.0f) * (radius - 26.0f);
        renderer.drawRotatedSprite("gui/widget/rimPointer.png", gauge, glm::length(tip - gauge) * 2.0f, vec2ToAngle(tip - gauge), color);
        renderer.drawSprite("gui/widget/rimGauge.png", gauge, gauge_size, steelColor());
        const float step = mark.second < heard_near ? heard_near_step : heard_distance_step;
        float distance = std::round(mark.second / step) * step;
        renderer.drawText(sp::Rect(gauge.x, gauge.y, 0, 0), distanceText(distance), sp::Alignment::Center, 15, bold_font, color);
    }
}

// As on Helms: above the finger while it is down.
void GuiSonarView::drawPressedHeading(sp::RenderTarget& renderer, glm::vec2 center)
{
    const float bearing = passiveBearing(center, pressed);
    const glm::vec2 label(pressed.x, std::max(pressed.y - 50.0f, rect.position.y + 20.0f));
    drawContactLabel(renderer, label, headingText(bearing), 30, bold_font, scope_palettes[int(palette)].ring);
}

void GuiSonarView::drawScope(sp::RenderTarget& renderer, glm::vec2 center, float radius)
{
    const glm::u8vec4 scope_line = scope_palettes[int(palette)].line;
    // Thirds: on Wide, a circle at half the range would mark the edge of a Detailed ping.
    for(int ring = 1; ring < 3; ring++)
        renderer.drawCircleOutline(center, radius * ring / 3.0f, 1.0f, glm::u8vec4(scope_line.r, scope_line.g, scope_line.b, 30));

    // Bearing ticks: 0 is up, clockwise, like the helms heading.
    for(int bearing = 0; bearing < 360; bearing += 10)
    {
        glm::vec2 direction = vec2FromAngle(float(bearing) - 90.0f);
        float length = (bearing % 30 == 0) ? 12.0f : 6.0f;
        renderer.drawLine(center + direction * (radius - length), center + direction * radius, scope_line);
        // A passive sonar distance takes the place of a number it would cover.
        bool covered = std::any_of(heard_texts.begin(), heard_texts.end(), [bearing](float text_bearing) {
            return std::abs(std::remainder(text_bearing - float(bearing), 360.0f)) < heard_text_spacing;
        });
        if (show_bearing_labels && bearing % 30 == 0 && !covered)
        {
            glm::vec2 label = center + direction * (radius + 20.0f);
            renderer.drawText(sp::Rect(label.x, label.y, 0, 0), string(bearing), sp::Alignment::Center, 20, bold_font, headingColor());
        }
    }

    if (my_spaceship)
    {
        float heading = my_spaceship->getRotation();
        float own_size = contactPixels(my_spaceship->getRadius(), shown_scale) * 2.0f;    // as large as another sub's echo
        // The small shape is brighter than the seabed, or it gets lost in a strong echo.
        const ScopeColors& colors = scope_palettes[int(palette)];
        const glm::u8vec4 color = getRange() > SpaceShip::sonar_detail ? colors.ring : colors.phosphor;
        renderer.drawRotatedSprite(my_spaceship->radar_trace, center, own_size + dark_edge * 2.0f, heading, glm::u8vec4(0, 0, 0, 255));
        renderer.drawRotatedSprite(my_spaceship->radar_trace, center, own_size, heading, color);
    }
}
