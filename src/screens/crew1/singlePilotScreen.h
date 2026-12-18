#ifndef SINGLE_PILOT_SCREEN_H
#define SINGLE_PILOT_SCREEN_H

#include "gui/gui2_overlay.h"
#include "gui/joystickConfig.h"

class GuiButton;
class GuiKeyValueDisplay;
class GuiLabel;
class GuiProgressbar;
class GuiRadarView;
class GuiSelector;
class GuiSonarView;
class GuiToggleButton;

// One person runs a whole sub from here, such as the crew's enemy. The computer does the other stations' work: it plots
// contacts and keeps them on the map, reloads the tubes, finds the power for the hull charger, and helps the sub hide.
class SinglePilotScreen : public GuiOverlay
{
private:
    GuiSonarView* sonar;
    GuiRadarView* radar;
    GuiKeyValueDisplay* noise_display;
    GuiKeyValueDisplay* cover_display;
    GuiLabel* cover_legend;
    GuiKeyValueDisplay* speed_display;
    GuiKeyValueDisplay* hull_display;
    GuiSelector* range_selector;
    GuiToggleButton* silent_button;
    GuiButton* fire_button;
    GuiLabel* torpedo_label;
    GuiProgressbar* hull_charge_bar;
    GuiButton* hull_button;
    GuiLabel* alert_label;
    float next_load_time = 0.0f;

    void selectTarget(bool enemies_only);
    void loadTubes();
    void fireTorpedo();
    void pressHullButton();
    void updateAlert();
public:
    SinglePilotScreen(GuiContainer* owner);

    virtual void onDraw(sp::RenderTarget& target) override;
    virtual void onUpdate() override;
};

#endif//SINGLE_PILOT_SCREEN_H
