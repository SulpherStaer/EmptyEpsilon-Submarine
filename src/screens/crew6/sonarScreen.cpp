#include <i18n.h>
#include "sonarScreen.h"
#include "main.h"
#include "spaceObjects/playerSpaceship.h"

#include "screenComponents/sonarView.h"
#include "screenComponents/alertOverlay.h"
#include "screenComponents/customShipFunctions.h"

#include "gui/gui2_button.h"
#include "gui/gui2_keyvaluedisplay.h"
#include "gui/gui2_selector.h"

SonarScreen::SonarScreen(GuiContainer* owner, ECrewPosition crew_position)
: GuiOverlay(owner, "SONAR_SCREEN", colorConfig.background)
{
    (new AlertLevelOverlay(this));

    (new GuiSonarView(this, "SONAR_VIEW"))->enablePassive()->setPosition(-135, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, GuiElement::GuiSizeMax);

    (new GuiButton(this, "SONAR_PING", tr("sonar", "Ping"), []() {
        if (my_spaceship)
            my_spaceship->commandSonarPing();
    }))->setPosition(-20, 120, sp::Alignment::TopRight)->setSize(250, 50);

    // Range mode, like real sonar frequencies: short is sharp, long reaches far but blurs (same sample count per ping).
    range_selector = new GuiSelector(this, "SONAR_RANGE_MODE", [](int index, string value) {
        if (my_spaceship)
            my_spaceship->commandSetSonarRange(value.toFloat());
    });
    range_selector->addEntry(tr("sonar", "Short"), "2000");
    range_selector->addEntry(tr("sonar", "Medium"), "6000");
    range_selector->addEntry(tr("sonar", "Long"), "18000");
    range_selector->setPosition(-20, 60, sp::Alignment::TopRight)->setSize(250, 50);

    range_display = new GuiKeyValueDisplay(this, "SONAR_RANGE", 0.4, tr("sonar", "Range"), "");
    range_display->setPosition(-20, 180, sp::Alignment::TopRight)->setSize(250, 40);

    // Lua custom buttons for this station (the scenario's sonar toggles) still land here.
    (new GuiCustomShipFunctions(this, crew_position, ""))->setPosition(-20, 240, sp::Alignment::TopRight)->setSize(250, GuiElement::GuiSizeMax);
}

void SonarScreen::onDraw(sp::RenderTarget& target)
{
    if (my_spaceship)
    {
        range_selector->setSelectionIndex(range_selector->indexByValue(string(int(my_spaceship->getSonarRange()))));
        range_display->setValue(string(my_spaceship->getSonarPingRange() / 1000.0f, 1) + DISTANCE_UNIT_1K);   // the picture's range; the selector shows the next ping's
    }
    GuiOverlay::onDraw(target);
}
