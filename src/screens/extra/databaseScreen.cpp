#include "databaseScreen.h"
#include "shipTemplate.h"
#include "scienceDatabase.h"

#include "screenComponents/databaseView.h"
#include "screenComponents/customShipFunctions.h"
#include "screenComponents/hullBackground.h"

DatabaseScreen::DatabaseScreen(GuiContainer* owner)
: GuiOverlay(owner, "DATABASE_SCREEN", colorConfig.background)
{
    new GuiHullBackground(this);
    (new DatabaseViewComponent(this))->setPosition(0, 0, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);

    (new GuiCustomShipFunctions(this, databaseView, ""))->setPosition(-20, 120, sp::Alignment::TopRight)->setSize(250, GuiElement::GuiSizeMax);
}
