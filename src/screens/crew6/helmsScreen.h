#ifndef HELMS_SCREEN_H
#define HELMS_SCREEN_H

#include "gui/gui2_overlay.h"
#include "gui/joystickConfig.h"

class GuiKeyValueDisplay;
class GuiLabel;
class GuiRadarView;
class GuiSonarView;

class HelmsScreen : public GuiOverlay
{
private:

    GuiKeyValueDisplay* energy_display;
    GuiKeyValueDisplay* heading_display;
    GuiKeyValueDisplay* velocity_display;
    GuiLabel* heading_hint;
    GuiLabel* wall_contact_label;
    GuiSonarView* sonar;
    GuiRadarView* radar;
public:
    HelmsScreen(GuiContainer* owner);

    virtual void onDraw(sp::RenderTarget& target) override;
    virtual void onUpdate() override;
};

#endif//HELMS_SCREEN_H
