#ifndef SONAR_VIEW_H
#define SONAR_VIEW_H

#include "gui/gui2_element.h"
#include "screenComponents/sonarMemory.h"
#include "seabed.h"
#include "sonarContact.h"
#include "sonarTerrain.h"
#include "spaceObjects/playerSpaceship.h"
#include <map>

// Sea creatures draw in their own look, picked from the template's radar trace (radar/creature_<look>...png).
enum class ECreatureLook
{
    None,
    Fish,       // a few bright sparks per fish of the shape, no shadow
    Plain,      // the radar trace's shape in speckle (any other creature_ trace)
    Tentacle,   // a kraken's arm tip (creature_tentacle), drawn plain with its arm reaching back to the body
    Leviathan   // the shape soft and spilling past its outline, so it reads as something huge
};

// Active sonar scope: a ping ring expands from the own ship and reveals contacts as it passes them.
// Echoes and terrain are snapshots taken when the ring hits; they stay, unchanged, until a newer ring sweeps their spot.
class GuiSonarView : public GuiElement
{
private:
    class Echo
    {
    public:
        P<SpaceObject> object;  // null once it is destroyed
        glm::vec2 position;
        float radius;
        float time;
        uint32_t seed;
        EContactClass contact_class;
        ECreatureLook look;
        float heading;      // degrees, at the moment the ring hit
        string trace;       // radar trace path, whose image is the creature's shape (empty for objects without one)
        glm::vec2 swim;     // the swim wave at the ping: phase, amplitude (see swimWave in the .cpp)
        std::vector<SeabedObject> arm;  // a kraken arm's discs, from the body to this tip, decided at the ping
    };
    std::vector<Echo> echoes;
    SonarTerrain terrain;
    P<PlayerSpaceship> scope_ship;          // whose echoes these are
    std::map<int32_t, glm::vec2> swim_waves;    // per creature id, decided at the latest ping
    int32_t last_ping_count;
    float ping_start_time;
    float previous_ring_distance;
    bool ping_active;
    bool show_bearing_labels;
    bool show_numbers = true;
    bool show_target = false;
    bool show_mine_rings = false;
    bool marking_enabled = false;
    float shown_scale = 0.0f;           // pixels per world unit in the latest frame
    P<SpaceObject> marked;
    std::vector<glm::vec2> outline;     // screen positions, while the mouse button is down
    ESonarPalette palette = ESonarPalette::Amber;
    int32_t last_discharge_count = -1;
    float discharge_time = -10.0f;
    bool show_memory = false;
    SonarMemoryLayer memory;
public:
    GuiSonarView(GuiContainer* owner, string id);

    virtual void onDraw(sp::RenderTarget& renderer) override;

    GuiSonarView* compact() { show_bearing_labels = false; return this; }
    GuiSonarView* setPalette(ESonarPalette value) { palette = value; return this; }   // station colours, see seabedReturnColor
    glm::u8vec4 headingColor() const;   // opaque scope line colour, for the radar heading ring drawn over the scope
    GuiSonarView* hideNumbers() { show_numbers = show_bearing_labels = false; return this; }
    GuiSonarView* enableTargetRing() { show_target = true; return this; }
    GuiSonarView* enableMineRings() { show_mine_rings = true; return this; }   // the trigger range of a mine labelled as one; a wrong label gets no ring
    GuiSonarView* enableMarking() { marking_enabled = true; return this; }     // tap a contact or draw around it, see getMarked
    P<SpaceObject> getMarked();     // null when nothing is marked or the mark has left the scope
    // Contacts by where the scope shows them, not by where they are now. identified_only: only what Weapons can aim at.
    P<SpaceObject> contactAt(glm::vec2 position, float max_range, bool identified_only);
    P<SpaceObject> nextContact(P<SpaceObject> current, bool skip_own_side);

    virtual bool onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseUp(glm::vec2 position, sp::io::Pointer::ID id) override;
    // For a sub one person runs: a plain map of the seabed that keeps what was pinged, named markers
    // instead of echoes, and a range selector that zooms without a ping (SonarMemoryLayer).
    GuiSonarView* enableMemory() { show_memory = true; return this; }
    SonarMemoryLayer& getMemory() { return memory; }
private:
    void updatePing(float range, float radius);
    void sweepOldMarks(glm::vec2 origin, float from, float to);
    P<SpaceObject> contactInOutline();
    void sampleTerrain(glm::vec2 origin, float range, float now, float radius);
    void drawTerrain(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawScope(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    void drawEchoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawCreature(sp::RenderTarget& renderer, const Echo& echo, glm::vec2 position, glm::vec2 center, float scale, float radius, glm::u8vec4 color);
    void speckle(sp::RenderTarget& renderer, glm::vec2 position, glm::vec2 center, float radius, float strength, float alpha, glm::u8vec4 tint);
    void drawOwnTorpedoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawIncomingTorpedoes(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    void drawHullDischarge(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawPingRing(sp::RenderTarget& renderer, glm::vec2 center, float ring, float radius);
    void drawCrtEffects(sp::RenderTarget& renderer, glm::vec2 center, float radius);
};

#endif//SONAR_VIEW_H
