#ifndef SONAR_VIEW_H
#define SONAR_VIEW_H

#include "gui/gui2_element.h"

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
        glm::u8vec4 color;
        float time;
        uint32_t seed;
    };
    std::vector<Echo> echoes;
    class TerrainSample
    {
    public:
        glm::vec2 position;
        float distance;     // from the ping origin, so the ring reaches it at distance / sound speed
        float brightness;
    };
    class TerrainPing
    {
    public:
        glm::vec2 origin;
        float time;
        std::vector<TerrainSample> samples;
    };
    std::vector<TerrainPing> terrain_pings;     // the latest ping, and the one before it until the new ring passes
    int32_t last_ping_count;
    float ping_start_time;
    float previous_ring_distance;
    bool ping_active;
    bool play_sound;
    bool show_bearing_labels;
public:
    GuiSonarView(GuiContainer* owner, string id);

    virtual void onDraw(sp::RenderTarget& renderer) override;

    GuiSonarView* enableSound() { play_sound = true; return this; }
    GuiSonarView* compact() { show_bearing_labels = false; return this; }
private:
    void updatePing(float range);
    void sampleTerrain(glm::vec2 origin, float range, float now);
    void drawTerrain(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawScope(sp::RenderTarget& renderer, glm::vec2 center, float radius);
    void drawEchoes(sp::RenderTarget& renderer, glm::vec2 center, float scale, float radius);
    void drawPingRing(sp::RenderTarget& renderer, glm::vec2 center, float ring, float radius);
    void drawCrtEffects(sp::RenderTarget& renderer, glm::vec2 center, float radius);
};

#endif//SONAR_VIEW_H
