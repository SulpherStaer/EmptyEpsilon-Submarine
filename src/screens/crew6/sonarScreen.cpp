#include <i18n.h>
#include "sonarScreen.h"
#include "main.h"
#include "passiveSonar.h"
#include "spaceObjects/playerSpaceship.h"

#include "screenComponents/sonarView.h"
#include "screenComponents/contactTrace.h"
#include "screenComponents/alertOverlay.h"
#include "screenComponents/customShipFunctions.h"
#include "screenComponents/databaseView.h"
#include "screenComponents/hullBackground.h"

#include "gui/gui2_button.h"
#include "gui/gui2_keyvaluedisplay.h"
#include "gui/gui2_label.h"
#include "gui/gui2_selector.h"
#include "gui/gui2_textentry.h"
#include "gui/gui2_togglebutton.h"
#include <cmath>

static constexpr float listen_interval = 5.0f;      // seconds between checks of what passive sonar hears, so the markers don't flicker
static constexpr float pulse_show_time = 8.0f;      // seconds another sub's pulse stays on screen
static constexpr int heading_step = 5;              // degrees

static string headingTo(glm::vec2 position)
{
    float bearing = passiveBearing(my_spaceship->getPosition(), position);
    return string(int(std::lround(bearing / float(heading_step))) * heading_step % 360);
}

SonarScreen::SonarScreen(GuiContainer* owner, ECrewPosition crew_position)
: GuiOverlay(owner, "SONAR_SCREEN", colorConfig.background)
{
    new GuiHullBackground(this);
    (new AlertLevelOverlay(this));

    sonar = (new GuiSonarView(this, "SONAR_VIEW"))->enableMarking();
    sonar->setPosition(0, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, GuiElement::GuiSizeMax);

    (new GuiButton(this, "SONAR_PING", tr("sonar", "Ping"), []() {
        if (my_spaceship)
            my_spaceship->commandSonarPing();
    }))->setPosition(-20, 120, sp::Alignment::TopRight)->setSize(250, 50);

    // Range mode, like real sonar frequencies: short is sharp, long reaches far but blurs (same sample count per ping).
    range_selector = createSonarRangeSelector(this, "SONAR_RANGE_MODE", [](int index, string value) {
        if (my_spaceship)
            my_spaceship->commandSetSonarRange(value.toFloat());
    });
    range_selector->setPosition(-20, 60, sp::Alignment::TopRight)->setSize(250, 50);

    range_display = new GuiKeyValueDisplay(this, "SONAR_RANGE", 0.4, tr("sonar", "Range"), "");
    range_display->setPosition(-20, 180, sp::Alignment::TopRight)->setSize(250, 40);

    // Lua custom buttons for this station (the scenario's sonar toggles) still land here.
    (new GuiCustomShipFunctions(this, crew_position, ""))->setPosition(-20, 240, sp::Alignment::TopRight)->setSize(250, GuiElement::GuiSizeMax);

    new GuiContactLegend(this);

    GuiElement* identify = new GuiElement(this, "IDENTIFY");
    identify->setPosition(20, -20, sp::Alignment::BottomLeft)->setSize(240, 285);
    contact_label = new GuiLabel(identify, "IDENTIFY_CONTACT", "", 20);
    contact_label->setPosition(0, 0, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, 40);
    for(EContactClass contact_class : contact_types)
    {
        int index = int(class_buttons.size());
        GuiToggleButton* button = new GuiToggleButton(identify, "IDENTIFY_" + string(index), contactClassName(contact_class), [this, contact_class](bool value) {
            labelMarked(value ? contact_class : EContactClass::Unknown);
        });
        button->setTextSize(20)->setPosition(float(index % 2) * 120.0f, 45.0f + float(index / 2) * 60.0f, sp::Alignment::TopLeft)->setSize(120, 60);
        class_buttons.emplace_back(contact_class, button);
    }
    trace_button = new GuiButton(identify, "IDENTIFY_TRACE", tr("sonar", "Identify"), [this]() {
        trace->open();
    });
    trace_button->setPosition(0, 45, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, 60);
    name_caption = new GuiLabel(identify, "IDENTIFY_NAME_CAPTION", tr("sonar", "Name"), 20);
    name_caption->setPosition(0, 240, sp::Alignment::TopLeft)->setSize(60, 45);
    name_entry = new GuiTextEntry(identify, "IDENTIFY_NAME", "");
    name_entry->setTextSize(24)->callback([this](string text) {
        if (my_spaceship)
            my_spaceship->commandSetSonarName(named, text);
    });
    name_entry->setPosition(60, 240, sp::Alignment::TopLeft)->setSize(180, 45);

    GuiElement* passive = new GuiElement(this, "PASSIVE");
    passive->setPosition(-20, -20, sp::Alignment::BottomRight)->setSize(430, 180)->setAttribute("layout", "verticalbottom");
    pulse_label = new GuiLabel(passive, "PULSE", "", 24);
    pulse_label->setColor(glm::u8vec4(255, 90, 70, 255))->addBackground()->setSize(GuiElement::GuiSizeMax, 45)->hide();

    (new GuiButton(this, "GUIDE_OPEN", tr("sonar", "Field guide"), [this]() {
        guide->show();
    }))->setPosition(-20, -75, sp::Alignment::BottomRight)->setSize(250, 50);

    // Last, so these cover the station.
    trace = new GuiContactTrace(this, sonar, [this]() {
        labelMarked(EContactClass::Unknown);
    });
    guide = new GuiOverlay(this, "GUIDE", colorConfig.background);
    new GuiHullBackground(guide);
    (new DatabaseViewComponent(guide))->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    (new GuiButton(guide, "GUIDE_CLOSE", tr("sonar", "Back to sonar"), [this]() {
        guide->hide();
    }))->setPosition(20, -20, sp::Alignment::BottomLeft)->setSize(250, 50);
    guide->hide();
}

void SonarScreen::labelMarked(EContactClass contact_class)
{
    if (my_spaceship)
        my_spaceship->commandSetSonarLabel(sonar->getMarked(), contact_class);
}

void SonarScreen::updateIdentify()
{
    P<SpaceObject> contact = sonar->getMarked();
    EContactClass current = contact ? contactClass(contact) : EContactClass::Undiscovered;
    // Torpedoes and the own side are recognised without Sonar.
    bool can_label = contact && current == my_spaceship->getSonarLabel(contact->getMultiplayerId());
    if (named != contact)
    {
        named = contact;
        name_entry->setText(contact ? my_spaceship->getSonarName(contact->getMultiplayerId()) : string(""));
    }
    const bool to_trace = contact && current == EContactClass::Undiscovered;
    if (!to_trace)
        trace->hide();
    trace_button->setVisible(to_trace);
    name_caption->setVisible(!to_trace);
    name_entry->setVisible(!to_trace)->setEnable(contact && current != EContactClass::Torpedo);
    if (!contact)
        contact_label->setText(tr("sonar", "Tap a contact"));
    else if (to_trace)
        contact_label->setText(tr("sonar", "Unidentified contact"));
    else if (current == EContactClass::Unknown)
        contact_label->setText(tr("sonar", "What is it?"));
    else
        contact_label->setText(contactName(contact));
    for(auto& entry : class_buttons)
    {
        entry.second->setValue(can_label && entry.first == current)->setEnable(can_label);
        entry.second->setVisible(!to_trace);
    }
}

void SonarScreen::listenForPulses()
{
    float now = engine->getElapsedTime();
    foreach(SpaceObject, obj, space_object_list)
    {
        P<SpaceShip> ship = obj;
        if (!ship || obj == my_spaceship)
            continue;
        int32_t count = ship->getSonarPingCount();
        auto known = ping_counts.find(obj->getMultiplayerId());
        // The first sighting only syncs the counter, so opening the station does not replay old pings.
        if (known != ping_counts.end() && known->second != count)
        {
            pulse_time = now;
            pulse_label->setText(tr("sonar", "SONAR PULSE DETECTED, heading {heading}").format({{"heading", headingTo(obj->getPosition())}}));
        }
        ping_counts[obj->getMultiplayerId()] = count;
    }
    pulse_label->setVisible(now - pulse_time < pulse_show_time);
}

// The moving things that stand out from the own noise. Torpedoes have their own warning on the scope.
void SonarScreen::listenForNoise()
{
    float now = engine->getElapsedTime();
    if (now < next_listen_time)
        return;
    next_listen_time = now + listen_interval;

    glm::vec2 origin = my_spaceship->getPosition();
    float own_speed = glm::length(my_spaceship->getVelocity());
    std::vector<P<SpaceObject>> heard;
    foreach(SpaceObject, obj, space_object_list)
    {
        if (obj == my_spaceship || trueContactClass(obj) == EContactClass::Torpedo || isKrakenArm(obj))
            continue;
        if (passiveHeard(glm::length(obj->getVelocity()), glm::length(obj->getPosition() - origin), own_speed))
            heard.push_back(obj);
    }
    sonar->setHeard(heard);
}

void SonarScreen::onUpdate()
{
    if (!my_spaceship)
        return;
    listenForPulses();
    listenForNoise();
}

void SonarScreen::onDraw(sp::RenderTarget& target)
{
    if (my_spaceship)
    {
        updateIdentify();
        range_selector->setSelectionIndex(range_selector->indexByValue(string(int(my_spaceship->getSonarRange()))));
        range_display->setValue(string(my_spaceship->getSonarPingRange() / 1000.0f, 1) + DISTANCE_UNIT_1K);   // the picture's range; the selector shows the next ping's
    }
    GuiOverlay::onDraw(target);
}
