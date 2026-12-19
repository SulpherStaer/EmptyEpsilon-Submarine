#ifndef SONAR_VIEW_H
#define SONAR_VIEW_H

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
    Tentacle,   // a kraken's arm tip (creature_tentacle), drawn plain with its arm reaching back to the body
    Leviathan   // the shape soft and spilling past its outline, so it reads as something huge
};

// Active sonar scope: a ping ring expands from the own ship and reveals contacts as it passes them.
// Echoes and terrain are snapshots taken when the ring hits; they stay, unchanged, until a newer ring sweeps their spot.
class GuiSonarView : public GuiElement
{
    friend class GuiEchoPicture;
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
        EEchoLook look;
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
    float view_range = 0.0f;            // see setRange
    float shown_scale = 0.0f;           // pixels per world unit in the latest frame
    P<SpaceObject> marked;
    std::vector<P<SpaceObject>> heard;
    std::vector<float> heard_texts;     // bearings of the distances on the rim, as last drawn
    std::vector<Echo> silhouette;       // see takeSilhouette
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
    GuiSonarView* enableMarking() { marking_enabled = true; return this; }     // tap a contact, see getMarked
    // The marked contact's echoes, kept as the latest ping showed it while Sonar draws around it (GuiContactTrace).
    bool takeSilhouette();
    void drawSilhouette(sp::RenderTarget& renderer, glm::vec2 center, glm::vec2 middle, float scale);     // middle: the world position at center
    std::vector<SeabedObject> silhouetteDiscs();    // in the world
    void setHeard(const std::vector<P<SpaceObject>>& objects) { heard = objects; }     // what passive sonar hears: marked on the rim
    P<SpaceObject> getMarked();     // null when nothing is marked or the mark has left the scope
    // Contacts by where the scope shows them, not by where they are now.
    P<SpaceObject> contactAt(glm::vec2 position, float max_range);
    P<SpaceObject> nextTarget(P<SpaceObject> current, bool hostile_only);

    virtual bool onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;
    // For a sub one person runs: a plain map of the seabed that keeps what was pinged, named markers
    // instead of echoes, and a range selector that zooms without a ping (SonarMemoryLayer).
    GuiSonarView* enableMemory() { show_memory = true; return this; }
    SonarMemoryLayer& getMemory() { return memory; }
private:
    void updatePing(float range, float radius);
    static std::vector<SeabedObject> echoDiscs(const Echo& echo);
    void sweepOldMarks(glm::vec2 origin, float from, float to);
    void sampleTerrain(glm::vec2 origin, float range, float now, float radius);
    void drawTerrain(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawScope(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    void drawEchoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void followTouched(Echo& echo);
    void drawShape(sp::RenderTarget& renderer, const Echo& echo, glm::vec2 position, glm::vec2 center, float scale, float radius, glm::u8vec4 color, bool is_selected);
    void speckle(sp::RenderTarget& renderer, glm::vec2 position, glm::vec2 center, float radius, float strength, float alpha, glm::u8vec4 tint, float cell);
    void drawOwnTorpedoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawIncomingTorpedoes(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    void drawHeard(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    void drawHullDischarge(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawPingRing(sp::RenderTarget& renderer, glm::vec2 center, float ring, float radius);
    void drawCrtEffects(sp::RenderTarget& renderer, glm::vec2 center, float radius);
};

// Short / Medium / Long, the same on every station; the callback gets the range as its value.
GuiSelector* createSonarRangeSelector(GuiContainer* owner, const string& id, GuiEntryList::func_t callback);

// How the scope shows something with this radar trace, in a small scope of its own: a picture for the field guide.
class GuiEchoPicture : public GuiSonarView
{
public:
    GuiEchoPicture(GuiContainer* owner, string id, string trace);
    virtual void onDraw(sp::RenderTarget& renderer) override;
private:
    string trace;
};

// What each contact colour means, in two columns. Goes in a top corner of every station with a scope.
class GuiContactLegend : public GuiElement
{
public:
    GuiContactLegend(GuiContainer* owner);
    virtual void onDraw(sp::RenderTarget& renderer) override;
};

#endif//SONAR_VIEW_H
