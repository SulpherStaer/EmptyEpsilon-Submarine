#ifndef SONAR_VIEW_H
#define SONAR_VIEW_H

#include "gui/gui2_element.h"
#include "screenComponents/sonarPassive.h"
#include "seabed.h"
#include <map>

// Sea creatures draw in their own look, picked from the template's radar trace (radar/creature_<look>...png).
enum class ECreatureLook
{
    None,
    Fish,       // a few bright sparks per fish of the shape, no shadow
    Plain,      // the radar trace's shape in speckle (any other creature_ trace)
    Tentacle,   // a kraken's arm tip (creature_tentacle), drawn plain with its arm reaching back to the body
    Leviathan   // the shape soft and spilling past its outline, leaving fading ghosts of earlier pings
};

// Active sonar scope: a ping ring expands from the own ship and reveals contacts as it passes them.
// Echoes are snapshots taken when the ring hits, so a contact that moves on leaves a fading ghost behind.
class GuiSonarView : public GuiElement
{
private:
    class Echo
    {
    public:
        glm::vec2 position;
        float radius;
        glm::u8vec4 color;  // faction ring colour; alpha 0 for no ring
        float time;
        uint32_t seed;
        ECreatureLook look;
        float heading;      // degrees, at the moment the ring hit
        string trace;       // radar trace path, whose image is the creature's shape (empty for objects without one)
        glm::vec2 swim;     // the swim wave at the ping: phase, amplitude (see swimWave in the .cpp)
        std::vector<SeabedObject> arm;  // a kraken arm's discs, from the body to this tip, decided at the ping
    };
    std::vector<Echo> echoes;
    class TerrainSample
    {
    public:
        glm::vec2 position;
        float distance;     // from the ping origin, so the ring reaches it at distance / sound speed
        float strength;     // 0..1, see seabedSonarReturns
    };
    class TerrainPing
    {
    public:
        glm::vec2 origin;
        float time;
        float bin_size;         // world units between samples along a ray
        float arc_per_distance; // angle between rays, in radians
        std::vector<TerrainSample> samples;
    };
    std::vector<TerrainPing> terrain_pings;     // the latest ping, and the one before it until the new ring passes
    std::map<int32_t, glm::vec2> swim_waves;    // per creature id, decided at the latest ping
    int32_t last_ping_count;
    float ping_start_time;
    float previous_ring_distance;
    bool ping_active;
    bool play_sound;
    bool show_bearing_labels;
    bool show_passive = false;
    ESonarPalette palette = ESonarPalette::Amber;
    SonarPassiveLayer passive;
public:
    GuiSonarView(GuiContainer* owner, string id);

    virtual void onDraw(sp::RenderTarget& renderer) override;

    GuiSonarView* enableSound() { play_sound = true; return this; }
    GuiSonarView* compact() { show_bearing_labels = false; return this; }
    GuiSonarView* setPalette(ESonarPalette value) { palette = value; return this; }   // station colours, see seabedReturnColor
    glm::u8vec4 headingColor() const;   // opaque scope line colour, for the radar heading ring drawn over the scope
    GuiSonarView* enablePassive() { show_passive = true; return this; }    // passive bearing strobes, Sonar station only
    float passiveRim() const { return show_passive ? 35.0f : 0.0f; }   // band outside the scope for passive volume bars
private:
    void updatePing(float range, float radius);
    void sampleTerrain(glm::vec2 origin, float range, float now, float radius);
    void drawTerrain(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawScope(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    void drawEchoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawCreature(sp::RenderTarget& renderer, const Echo& echo, glm::vec2 position, glm::vec2 center, float scale, float radius, float alpha);
    void speckle(sp::RenderTarget& renderer, glm::vec2 position, glm::vec2 center, float radius, float strength, float alpha);
    void drawPingRing(sp::RenderTarget& renderer, glm::vec2 center, float ring, float radius);
    void drawCrtEffects(sp::RenderTarget& renderer, glm::vec2 center, float radius);
};

#endif//SONAR_VIEW_H
