#ifndef SONAR_SCREEN_H
#define SONAR_SCREEN_H

#include "gui/gui2_overlay.h"
#include "playerInfo.h"
#include "sonarContact.h"
#include <map>
#include <utility>
#include <vector>

class GuiButton;
class GuiContactTrace;
class GuiKeyValueDisplay;
class GuiLabel;
class GuiSelector;
class GuiSonarView;
class GuiTextEntry;
class GuiToggleButton;

// Replaces the Science station: the sonar scope and its controls, the types that tell the other stations what each
// contact is, and what passive sonar hears.
class SonarScreen : public GuiOverlay
{
private:
    GuiSonarView* sonar;
    GuiKeyValueDisplay* range_display;
    GuiSelector* range_selector;
    GuiLabel* contact_label;
    std::vector<std::pair<EContactClass, GuiToggleButton*>> class_buttons;
    GuiLabel* name_caption;
    GuiTextEntry* name_entry;
    GuiButton* trace_button;
    GuiOverlay* guide;          // the field guide, over the whole station
    GuiContactTrace* trace;     // a contact has to be drawn around before it gets a type or a name
    P<SpaceObject> named;       // whose name is in name_entry
    GuiLabel* pulse_label;
    std::map<int32_t, int32_t> ping_counts;     // by multiplayer id
    float pulse_time = -1000.0f;
    float next_listen_time = 0.0f;

    void labelMarked(EContactClass contact_class);
    void updateIdentify();
    void listenForPulses();
    void listenForNoise();
public:
    SonarScreen(GuiContainer* owner, ECrewPosition crew_position=scienceOfficer);

    virtual void onDraw(sp::RenderTarget& target) override;
    virtual void onUpdate() override;
};

#endif//SONAR_SCREEN_H
