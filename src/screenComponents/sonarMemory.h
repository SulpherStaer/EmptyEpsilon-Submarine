#ifndef SONAR_MEMORY_H
#define SONAR_MEMORY_H

#include "graphics/renderTarget.h"
#include "spaceObjects/spaceObject.h"
#include <map>
#include <tuple>
#include <vector>

// How far in front of its centre a kraken's arms grow, as a fraction of its radius (the head in creature_kraken.png).
static constexpr float kraken_mouth = 0.75f;

// The computer's plot for a sub one person runs (Single Pilot): every contact a ping found stays on the map where it was
// last known, and one that is still heard is followed. Plus help with hiding: where rock
// blocks the known enemy's sonar, and whether an enemy ping just saw the sub. It only uses what the sub could work out
// itself: a noise that no ping has found yet is a bearing at the rim, without a range.
class SonarMemoryLayer
{
public:
    enum class ECover
    {
        Unknown,    // no enemy sub found yet
        Hidden,
        Exposed
    };

    void echo(P<SpaceObject> obj, glm::vec2 position, float now);
    // The ping ring went over this band: a contact remembered there that didn't echo has left.
    void ringPassed(glm::vec2 origin, float from, float to, float ping_start);
    void ping(glm::vec2 origin, float range);
    void update(float now, float range);
    // The seabed in flat shades from low to high: full colour where a ping has seen it, dim where it is only known from
    // the chart. ring is how far the latest ping has come.
    void drawFloor(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius, float ring);
    void drawCover(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void draw(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius, float now);

    P<SpaceObject> closestTo(glm::vec2 position, float max_range);
    P<SpaceObject> next(P<SpaceObject> current, bool enemies_only);
    ECover getCover() const { return cover; }
    float getPingTime() const { return ping_time; }     // when another sub's ping last reached this one
    bool wasSeen() const { return ping_seen; }          // whether that ping could see it
    string getPinger() const { return ping_name; }
    static constexpr float ping_alert_time = 6.0f;      // seconds an enemy ping is shown
private:
    class Contact
    {
    public:
        P<SpaceObject> object;
        glm::vec2 position;
        float rotation;
        glm::vec2 error;    // the echo's position error, kept while the contact is followed
        float time;
        bool followed;
    };
    class CoverGrid
    {
    public:
        glm::vec2 threat;
        glm::vec2 corner;
        float cell = 0.0f;
        std::vector<bool> hidden;   // row by row, cover_cells to a row
    };
    class Ping
    {
    public:
        glm::vec2 origin;
        float range;
    };
    class FloorTile
    {
    public:
        std::vector<uint8_t> band;      // height step per cell, row by row
        std::vector<int32_t> seen_by;   // the first ping that saw the cell, or -1
        size_t checked = 0;             // pings already worked in
    };
    const Contact* bodyOf(const Contact& arm) const;    // a kraken arm's known body, or nullptr
    void drawArms(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void fillTile(FloorTile& tile, glm::vec2 corner, float cell, int& budget);
    void listenForPings(float now);
    void updateCover(float range);

    std::map<int32_t, Contact> contacts;    // by multiplayer id
    std::map<int32_t, int32_t> ping_counts;
    float ping_time = -1000.0f;
    bool ping_seen = false;
    glm::vec2 ping_direction{0.0f, -1.0f};
    string ping_name;
    std::vector<Ping> pings;    // every own ping, so the map never fades
    std::map<std::tuple<int, int, int>, FloorTile> floor_tiles;     // zoom step, x, y
    int32_t floor_seed = 0;
    std::vector<float> floor_features;
    ECover cover = ECover::Unknown;
    CoverGrid shown;
    CoverGrid pending;      // worked out a few cells per frame, then swapped in
};

#endif//SONAR_MEMORY_H
