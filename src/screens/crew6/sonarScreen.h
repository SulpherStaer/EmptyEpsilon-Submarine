#ifndef SONAR_SCREEN_H
#define SONAR_SCREEN_H

#include "gui/gui2_overlay.h"
#include "playerInfo.h"

class GuiKeyValueDisplay;
class GuiSelector;

// Replaces the Science station: the full sonar scope plus the sonar controls. No scanning.
class SonarScreen : public GuiOverlay
{
private:
    GuiKeyValueDisplay* range_display;
    GuiSelector* range_selector;
public:
    SonarScreen(GuiContainer* owner, ECrewPosition crew_position=scienceOfficer);

    virtual void onDraw(sp::RenderTarget& target) override;
};

#endif//SONAR_SCREEN_H
