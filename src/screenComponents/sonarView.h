#ifndef SONAR_VIEW_H
#define SONAR_VIEW_H

#include "gui/gui2_button.h"
#include "gui/gui2_element.h"
#include "gui/gui2_selector.h"
#include "screenComponents/sonarMemory.h"
#include "seabed.h"
#include "sonarContact.h"
#include "sonarTerrain.h"
#include "spaceObjects/playerSpaceship.h"
#include <map>

// How a contact is drawn, picked from its template's radar trace.
enum class EEchoLook
{
    Dot,        // it has no radar trace
    Fish,       // a few bright sparks per fish of the shape, no shadow
    Plain,      // the radar trace's shape in speckle (a sub, a structure, any other creature)
    Tentacle,   // a kraken's arm tip, drawn as the whole arm reaching back to the body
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
        float time;         // when its ping started
        uint32_t seed;
        EContactClass contact_class;
        EEchoLook look;
        float heading;      // degrees, at the moment the ring hit
        string trace;       // radar trace path, whose image is the creature's shape (empty for objects without one)
        glm::vec2 swim;     // the swim wave at the ping: phase, amplitude (see swimWave in the .cpp)
        std::vector<SeabedObject> arm;  // a kraken arm's discs, from the body to this tip, decided at the ping
        std::vector<bool> seen;     // per disc, for a contact that only engine echoes found; empty: all of it
    };
    std::vector<Echo> echoes;
    SonarTerrain terrain;
    P<PlayerSpaceship> scope_ship;          // whose echoes these are
    int32_t scope_seabed = 0;               // the seed of the seabed they show
    // A ping on its way out. Several can travel at once.
    class Ring
    {
    public:
        int32_t number;         // rises with every ring, see ringNumber
        float start_time;
        float range;
        float distance = 0.0f;  // how far it was in the latest frame
        bool is_engine_echo = false;    // see showEngineEchoes
        std::map<int32_t, glm::vec2> swim_waves{};  // per creature id, decided at the ping
    };
    std::vector<Ring> rings;    // oldest first, so farthest out first
    int32_t last_ping_count;
    int32_t engine_echoes = 0;          // since the last ping
    float next_engine_echo = 0.0f;      // time
    float engine_reach = 0.0f;          // 0 while there are no engine echoes
    bool engine_echoes_shown = false;
    bool show_bearing_labels;
    bool show_numbers = true;
    bool show_target = false;
    bool show_mine_rings = false;
    bool marking_enabled = false;
    float view_range = 0.0f;            // see setRange
    float shown_scale = 0.0f;           // pixels per world unit in the latest frame
    P<SpaceObject> marked;
    glm::vec2 pressed{0.0f, 0.0f};      // on the screen
    bool is_pressed = false;
    std::vector<P<SpaceObject>> heard;
    std::vector<float> heard_texts;     // bearings of the distances on the rim, as last drawn
    float shown_radius = 0.0f;          // pixels
    std::vector<Echo> silhouette;       // the next three: see takeRegion
    std::vector<Echo> region_echoes;
    SonarTerrain region_terrain;
    ESonarPalette palette = ESonarPalette::Amber;
    int32_t last_discharge_count = -1;
    float discharge_time = -10.0f;
    bool show_memory = false;
    SonarMemoryLayer memory;
public:
    GuiSonarView(GuiContainer* owner, string id);

    virtual void onDraw(sp::RenderTarget& renderer) override;

    // How much this scope shows, for a station that picks it itself; otherwise it follows the last ping. Either way only
    // pings fill the picture.
    void setRange(float range) { view_range = range; }
    float getRange();
    GuiSonarView* compact() { show_bearing_labels = false; return this; }
    GuiSonarView* setPalette(ESonarPalette value) { palette = value; return this; }   // station colours, see seabedReturnColor
    glm::u8vec4 headingColor() const;   // opaque scope line colour, for the radar heading ring drawn over the scope
    GuiSonarView* hideNumbers() { show_numbers = show_bearing_labels = false; return this; }
    GuiSonarView* showTarget() { show_target = true; return this; }            // for Weapons: marks the target; a click only finds what can be one
    GuiSonarView* enableMineRings() { show_mine_rings = true; return this; }   // the trigger range of a contact typed Mine, if it is one
    // Without a ping: what the own engine's noise lights up close by (passiveEchoReach).
    GuiSonarView* showEngineEchoes() { engine_echoes_shown = true; return this; }
    GuiSonarView* enableMarking() { marking_enabled = true; return this; }     // tap a contact, see getMarked. Pressing shows the heading
    // Keeps the picture as it is now, while Sonar finds the marked contact in it and draws around it (GuiContactTrace).
    bool takeRegion();
    // A round, magnified piece of that picture. middle: the world position at center.
    void drawRegion(sp::RenderTarget& renderer, glm::vec2 center, glm::vec2 middle, float scale, float radius);
    float getShownScale() const { return shown_scale; }
    std::vector<SeabedObject> silhouetteDiscs();    // of the marked contact, in the world
    void setHeard(const std::vector<P<SpaceObject>>& objects) { heard = objects; }     // what passive sonar hears: marked on the rim
    P<SpaceObject> getMarked();     // null when nothing is marked or the mark has left the scope
    // Contacts by where the scope shows them, not by where they are now.
    P<SpaceObject> contactAt(glm::vec2 position, float max_range);
    P<SpaceObject> nextTarget(P<SpaceObject> current, bool hostile_only);

    virtual bool onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseUp(glm::vec2 position, sp::io::Pointer::ID id) override;
    // For a sub one person runs: a plain map of the seabed that keeps what was pinged, named markers
    // instead of echoes, and a range selector that zooms without a ping (SonarMemoryLayer).
    GuiSonarView* enableMemory() { show_memory = true; return this; }
    SonarMemoryLayer& getMemory() { return memory; }
private:
    void updatePings(float radius);
    int32_t ringNumber() const;
    void moveRing(Ring& ring, float now);
    static std::vector<SeabedObject> echoDiscs(const Echo& echo);
    void sweepOldMarks(const Ring& ring, glm::vec2 origin, float to);
    void sampleTerrain(Ring& ring, glm::vec2 origin, float radius);
    // origin: the world position at center. zoom: how many times as large as on the scope.
    void drawTerrain(sp::RenderTarget& renderer, const SonarTerrain& picture, glm::vec2 origin, glm::vec2 center, float scale, float radius, float zoom);
    void drawScope(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    void drawEchoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void followTouched(Echo& echo);
    void drawShape(sp::RenderTarget& renderer, const Echo& echo, glm::vec2 position, glm::vec2 center, float scale, float radius, glm::u8vec4 color, bool is_selected, float zoom = 1.0f);
    void speckle(sp::RenderTarget& renderer, glm::vec2 position, glm::vec2 center, float radius, float strength, float alpha, glm::u8vec4 tint, float cell);
    void drawOwnTorpedoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawIncomingTorpedoes(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    void drawHeard(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    void drawPressedHeading(sp::RenderTarget& renderer, glm::vec2 center);
    void drawHullDischarge(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawPingRing(sp::RenderTarget& renderer, glm::vec2 center, float ring, float radius);
    void drawCrtEffects(sp::RenderTarget& renderer, glm::vec2 center, float radius);
};

// A heading (0 or more) with one decimal: 0.0 up to 359.9.
string headingText(float heading);

// Detailed / Wide, the same on every station; the callback gets the range as its value.
GuiSelector* createSonarRangeSelector(GuiContainer* owner, const string& id, GuiEntryList::func_t callback);

// The button that sends a ping. It counts down the seconds until the next one.
class GuiPingButton : public GuiButton
{
public:
    GuiPingButton(GuiContainer* owner, const string& id);
    virtual void onDraw(sp::RenderTarget& renderer) override;
};

// What each contact colour means, in two columns. Goes in a top corner of every station with a scope.
class GuiContactLegend : public GuiElement
{
public:
    GuiContactLegend(GuiContainer* owner);
    virtual void onDraw(sp::RenderTarget& renderer) override;
};

#endif//SONAR_VIEW_H
