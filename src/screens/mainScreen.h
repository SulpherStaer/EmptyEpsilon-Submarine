#include <memory>
#ifndef MAIN_SCREEN_H
#define MAIN_SCREEN_H

#include "engine.h"
#include "screenComponents/helpOverlay.h"
#include "gui/gui2_canvas.h"
#include "threatLevelEstimate.h"

class GuiViewportMainScreen;
class GuiRadarView;
class GuiSonarView;
class GuiKeyValueDisplay;
class GuiLabel;
class GuiCommsOverlay;
class GuiHelpOverlay;
class ImpulseSound;

class ScreenMainScreen : public GuiCanvas, public Updatable
{
    P<ThreatLevelEstimate> threat_estimate;
private:
    void updateInstruments();

    GuiViewportMainScreen* viewport;
    GuiHelpOverlay* keyboard_help;
    string keyboard_general = "";
    GuiRadarView* main_screen_radar;
    GuiRadarView* tactical_radar;
    GuiElement* instruments;    // the sonar with the sub's readouts around it
    GuiSonarView* sonar_view;
    GuiLabel* wall_contact_label;
    GuiKeyValueDisplay* heading_display;
    GuiKeyValueDisplay* speed_display;
    GuiKeyValueDisplay* hull_display;
    GuiKeyValueDisplay* hull_charge_display;
    GuiKeyValueDisplay* stock_display;
    std::vector<GuiKeyValueDisplay*> tube_displays;
    std::vector<GuiKeyValueDisplay*> torpedo_displays;
    GuiCommsOverlay* onscreen_comms;
    std::unique_ptr<ImpulseSound> impulse_sound;
public:
    ScreenMainScreen(RenderLayer* render_layer);

    virtual void destroy() override;

    virtual void update(float delta) override;

    virtual bool onPointerDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;
};

#endif//MAIN_SCREEN_H
