#ifndef SEABED_H
#define SEABED_H

#include <glm/vec2.hpp>
#include <glm/gtc/type_precision.hpp>
#include <cstdint>
#include <vector>

// Seabed terrain shared by server and clients. Every machine builds the same heightmap from a replicated
// seed and feature list, so no map data is sent. Height 0 is the deepest floor, 1 the shallowest rock.
// Integer hashing and plain float arithmetic only, so GCC and MSVC builds agree.

// Feature list layout, flat so it replicates as one vector: kind, width, point count, then x,y per point.
static constexpr float seabed_channel = 0.0f;
static constexpr float seabed_ridge = 1.0f;     // a full-height ridge; a lower ridge stores its own height (0..1) as kind
static constexpr float seabed_cell_size = 500.0f;   // world units between cached height samples

void seabedAddFeature(std::vector<float>& features, float kind, float width, const std::vector<glm::vec2>& points);
// boulders: include the small rubble only a ping shows. Charts and wall collisions leave it out, so they agree.
float seabedHeight(int32_t seed, const std::vector<float>& features, glm::vec2 position, bool boulders = true);
// Contour lines at a height, for a chart: point pairs (start, end) over a square of cells x cells samples from corner.
std::vector<glm::vec2> seabedContour(int32_t seed, const std::vector<float>& features, glm::vec2 corner, float cell_size,
    int cells, float level);
// Height at the centre of a grid cell, cached until the seed or the features change.
float seabedCellHeight(int32_t seed, const std::vector<float>& features, glm::ivec2 cell);

static constexpr float seabed_relief = 1500.0f;         // world units from the deepest floor to the shallowest rock
static constexpr float seabed_listener_height = 0.87f;  // the sub's depth as a seabed height; rock this high is a wall
// The height steps on every map (Relay, the GM, Single Pilot), from low to high; the last is a wall.
static constexpr float seabed_map_levels[] = {0.25f, 0.4f, 0.55f, 0.7f, seabed_listener_height};

// One ping's echoes on a polar grid around origin: returns[bearing * bin_count + bin], 0 (none) to 1 (a wall at
// the sub's depth). Bearing i points at angle i * 360 / bearing_count degrees (0 = +x, turning towards +y); bin n
// sits at distance (n + 1) * range / bin_count. Rock hidden behind a nearer rise is in acoustic shadow and returns 0.
// Return strength rises with height, plus some for slopes facing the sub; flat deep floor is a dark speckled field.
// Something floating above the floor (a fish, a sub, a monster), as a sphere: it echoes, and the floor behind it
// is in shadow where the sight line passes through it. Height is its centre above the floor in seabed heights (0..1).
class SeabedObject
{
public:
    glm::vec2 position;
    float radius;   // world units
    float height;
    bool echoes = true; // false: casts its shadow only, for sea creatures the sonar draws in their own look
    float half_height = -1.0f;  // vertical half size at the centre, world units; below 0: the radius (a sphere).
                                // A flat disc (a fin, a tentacle) casts a shorter shadow than a thick one.
};
// Whether a ping from origin reaches a contact at target: no rock between them rises above the straight sound path
// from the listener's depth to top_height (world units above the deepest floor). Rock within clearance of the target
// is ignored, because terrain does not stop movement and a contact may sit on or in it. Maps leave out boulders.
bool seabedLineOfSight(int32_t seed, const std::vector<float>& features, glm::vec2 origin, glm::vec2 target, float top_height,
    float clearance, bool boulders = true);
std::vector<float> seabedSonarReturns(int32_t seed, const std::vector<float>& features, glm::vec2 origin, float range,
    int bearing_count, int bin_count, uint32_t speckle_seed, const std::vector<SeabedObject>& objects = {});
// Scope colour scheme per station: amber for Sonar and the main screen, red for Weapons, sea-green for Helms.
enum class ESonarPalette
{
    Amber,
    Red,
    SeaGreen
};

// The sonar's colour for a return strength, opaque. Amber: black, red, orange, yellow, pale yellow (JW Fisher style).
glm::u8vec4 seabedReturnColor(float strength, ESonarPalette palette = ESonarPalette::Amber);

#endif//SEABED_H
