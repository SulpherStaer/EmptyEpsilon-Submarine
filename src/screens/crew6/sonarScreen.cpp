#include <i18n.h>
#include "sonarScreen.h"
#include "main.h"
#include "passiveSonar.h"
#include "spaceObjects/playerSpaceship.h"

#include "screenComponents/sonarView.h"
#include "screenComponents/alertOverlay.h"
#include "screenComponents/customShipFunctions.h"

#include "gui/gui2_button.h"
#include "gui/gui2_keyvaluedisplay.h"
#include "gui/gui2_label.h"
#include "gui/gui2_selector.h"
#include "gui/gui2_togglebutton.h"
#include <algorithm>
#include <cmath>

static constexpr float listen_interval = 5.0f;      // seconds between updates of what passive sonar hears, so the text holds still
static constexpr float pulse_show_time = 8.0f;      // seconds another sub's pulse stays on screen
static constexpr size_t heard_rows = 4;
static constexpr float distance_step = 500.0f;      // passive sonar only guesses the distance, in metres
static constexpr int heading_step = 5;              // degrees

static string headingTo(glm::vec2 position)
{
    float bearing = passiveBearing(my_spaceship->getPosition(), position);
    return string(int(std::lround(bearing / float(heading_step))) * heading_step % 360);
}

SonarScreen::SonarScreen(GuiContainer* owner, ECrewPosition crew_position)
: GuiOverlay(owner, "SONAR_SCREEN", colorConfig.background)
{
    (new AlertLevelOverlay(this));

    sonar = (new GuiSonarView(this, "SONAR_VIEW"))->enableMarking();
    sonar->setPosition(-135, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, GuiElement::GuiSizeMax);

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

    GuiElement* identify = new GuiElement(this, "IDENTIFY");
    identify->setPosition(20, -20, sp::Alignment::BottomLeft)->setSize(240, 240);
    contact_label = new GuiLabel(identify, "IDENTIFY_CONTACT", "", 20);
    contact_label->addBackground()->setPosition(0, 0, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, 45);
    for(EContactClass contact_class : {EContactClass::Creature, EContactClass::Vehicle, EContactClass::Structure, EContactClass::Mine})
    {
        int index = int(class_buttons.size());
        GuiToggleButton* button = new GuiToggleButton(identify, "IDENTIFY_" + string(index), contactClassName(contact_class), [this, contact_class](bool value) {
            labelMarked(value ? contact_class : EContactClass::Unknown);
        });
        button->setTextSize(20)->setPosition(float(index % 2) * 120.0f, 50.0f + float(index / 2) * 70.0f, sp::Alignment::TopLeft)->setSize(120, 70);
        class_buttons.emplace_back(contact_class, button);
    }
    clear_button = new GuiButton(identify, "IDENTIFY_CLEAR", tr("sonar", "Clear label"), [this]() { labelMarked(EContactClass::Unknown); });
    clear_button->setTextSize(24)->setPosition(0, 190, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, 50);

    GuiElement* passive = new GuiElement(this, "PASSIVE");
    passive->setPosition(-20, -20, sp::Alignment::BottomRight)->setSize(430, 180)->setAttribute("layout", "verticalbottom");
    for(size_t row = 0; row < heard_rows; row++)
    {
        GuiLabel* label = new GuiLabel(passive, "HEARD_" + string(int(row)), "", 20);
        label->addBackground()->setSize(GuiElement::GuiSizeMax, 33)->hide();
        heard_labels.push_back(label);
    }
    pulse_label = new GuiLabel(passive, "PULSE", "", 24);
    pulse_label->setColor(glm::u8vec4(255, 90, 70, 255))->addBackground()->setSize(GuiElement::GuiSizeMax, 45)->hide();
}

void SonarScreen::labelMarked(EContactClass contact_class)
{
    if (my_spaceship)
        my_spaceship->commandSetSonarLabel(sonar->getMarked(), contact_class);
}

void SonarScreen::updateIdentify()
{
    P<SpaceObject> contact = sonar->getMarked();
    // Torpedoes and the own side are recognised without a label.
    bool can_label = contact && (!isIdentified(contact) || my_spaceship->getSonarLabel(contact->getMultiplayerId()) != EContactClass::Unknown);
    EContactClass current = contact ? contactClass(contact) : EContactClass::Unknown;
    if (!contact)
        contact_label->setText(tr("sonar", "Tap or circle a contact"));
    else if (current == EContactClass::Unknown)
        contact_label->setText(tr("sonar", "What is it?"));
    else
        contact_label->setText(contactName(contact));
    for(auto& entry : class_buttons)
        entry.second->setValue(can_label && entry.first == current)->setEnable(can_label);
    clear_button->setEnable(can_label && current != EContactClass::Unknown);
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

// The loudest moving things that stand out from the own noise. Torpedoes have their own warning on the scope.
void SonarScreen::listenForNoise()
{
    float now = engine->getElapsedTime();
    if (now < next_listen_time)
        return;
    next_listen_time = now + listen_interval;

    glm::vec2 origin = my_spaceship->getPosition();
    float own_speed = glm::length(my_spaceship->getVelocity());
    std::vector<std::pair<float, glm::vec2>> heard;     // loudness, position
    foreach(SpaceObject, obj, space_object_list)
    {
        if (obj == my_spaceship || trueContactClass(obj) == EContactClass::Torpedo || isKrakenArm(obj))
            continue;
        float speed = glm::length(obj->getVelocity());
        float distance = glm::length(obj->getPosition() - origin);
        if (passiveHeard(speed, distance, own_speed))
            heard.emplace_back(passiveLoudness(speed, distance), obj->getPosition());
    }
    std::sort(heard.begin(), heard.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for(size_t row = 0; row < heard_labels.size(); row++)
    {
        heard_labels[row]->setVisible(row < heard.size());
        if (row >= heard.size())
            continue;
        float steps = std::max(std::round(glm::length(heard[row].second - origin) / distance_step), 1.0f);
        heard_labels[row]->setText(tr("sonar", "Something detected {distance} m away, heading {heading}").format({
            {"distance", string(int(steps * distance_step))}, {"heading", headingTo(heard[row].second)}}));
    }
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
