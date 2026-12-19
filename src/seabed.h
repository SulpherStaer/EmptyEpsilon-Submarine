#ifndef SEABED_H
#define SEABED_H

#include <glm/vec2.hpp>
#include <glm/gtc/type_precision.hpp>
#include <cstddef>
#include <cstdint>
#include <vector>

// Seabed terrain shared by server and clients. Every machine builds the same heightmap from a replicated
// seed and feature list, so no map data is sent. Height 0 is the deepest floor, 1 the shallowest rock.
// Integer hashing and plain float arithmetic only, so GCC and MSVC builds agree.

// The same pseudo-random value in 0..1 for the same numbers, on every machine.
float seabedNoise(uint32_t seed, int32_t x, int32_t y);

// Feature list layout, flat so it replicates as one vector: kind, width, point count, then x,y per point.
static constexpr float seabed_channel = 0.0f;
static constexpr float seabed_ridge = 1.0f;     // a full-height ridge; a lower ridge stores its own height (0..1) as kind
static constexpr float seabed_cell_size = 500.0f;   // world units between cached height samples

void seabedAddFeature(std::vector<float>& features, float kind, float width, const std::vector<glm::vec2>& points);
// Where the feature that begins at this index ends (the next one's begin), or begin itself when no whole feature is left.
size_t seabedFeatureEnd(const std::vector<float>& features, size_t begin);
// The index where the wall under a point begins: the narrowest ridge within margin of it, so a wall on a hill can be
// picked, or features.size() for none.
size_t seabedWallAt(const std::vector<float>& features, glm::vec2 position, float margin);
// On deep floor a full ridge reaches the sub's depth this share of its width from its centre line.
static constexpr float seabed_wall_reach = 0.6f;
// Takes away the part of every ridge that has rock within radius of a point: a ridge can end up shorter, in two, or gone.
void seabedErase(std::vector<float>& features, glm::vec2 position, float radius);

// A greyscale picture as the seabed instead of a seed: black (0) is the deepest floor, white (255) rock. The packed
// form is what the server replicates: id, columns, rows, width in world units, the seed
// of the generated seabed around the picture, then the pixels, four to a word.
static constexpr int seabed_image_side = 400;   // more pixels than this per side are averaged; keeps it under 200 KB
std::vector<uint32_t> seabedPackImage(const std::vector<uint8_t>& grey, int columns, int rows, float width, int32_t outside_seed);
// Makes a packed picture this machine's current one and returns its id. Passing that id as the seed to any function
// here builds the seabed from the picture, centred on 0,0. Cheap when it is the current one already.
int32_t seabedUseImage(const std::vector<uint32_t>& packed);
// The seabed as such a picture, side x side pixels, seabed_map_reach to every side of 0,0; boulders left out.
std::vector<uint8_t> seabedDrawImage(int32_t seed, const std::vector<float>& features, int side);
// A greyscale picture as an (uncompressed) PNG file.
std::vector<uint8_t> seabedEncodePng(const std::vector<uint8_t>& grey, int columns, int rows);
// boulders: include the small rubble only a ping shows. Charts and wall collisions leave it out, so they agree.
float seabedHeight(int32_t seed, const std::vector<float>& features, glm::vec2 position, bool boulders = true);
static constexpr float seabed_map_reach = 60000.0f;     // how far from 0,0 (x and y) a saved picture goes
// The closest point from where a circle of this radius is clear of rock; the point itself if it is clear already.
glm::vec2 seabedNearestWater(int32_t seed, const std::vector<float>& features, glm::vec2 position, float radius);
// Contour lines at a height, for a chart: point pairs (start, end) over a square of cells x cells samples from corner.
std::vector<glm::vec2> seabedContour(int32_t seed, const std::vector<float>& features, glm::vec2 corner, float cell_size,
    int cells, float level);
// Height at the centre of a grid cell, cached until the seed or the features change.
float seabedCellHeight(int32_t seed, const std::vector<float>& features, glm::ivec2 cell);

static constexpr float seabed_relief = 1500.0f;         // world units from the deepest floor to the shallowest rock
static constexpr float seabed_listener_height = 0.87f;  // the sub's depth as a seabed height; rock this high is a wall
// The height steps on every map (Relay, the GM, Single Pilot), from low to high; the last is a wall.
static constexpr float seabed_map_levels[] = {0.25f, 0.4f, 0.55f, 0.7f, seabed_listener_height};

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
// is ignored, because a contact may sit against it or start in it. Maps leave out boulders.
bool seabedLineOfSight(int32_t seed, const std::vector<float>& features, glm::vec2 origin, glm::vec2 target, float top_height,
    float clearance, bool boulders = true);
// One ping's echoes on a polar grid around origin: returns[bearing * bin_count + bin], 0 (none) to 1 (a wall at
// the sub's depth). Bearing i points at angle i * 360 / bearing_count degrees (0 = +x, turning towards +y); bin n
// sits at distance (n + 1) * range / bin_count. Rock hidden behind a nearer rise is in acoustic shadow and returns 0.
// Return strength rises with height, plus some for slopes facing the sub; flat deep floor is a dark speckled field.
// Distance doesn't weaken it: pings of several ranges share one picture, and each would show a dark rim.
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
