#include <i18n.h>
#include "main.h"
#include "playerInfo.h"
#include "passiveSonar.h"
#include "vectorUtils.h"
#include "spaceObjects/playerSpaceship.h"
#include "singlePilotScreen.h"

#include "screenComponents/aimLock.h"
#include "screenComponents/alertOverlay.h"
#include "screenComponents/commsOverlay.h"
#include "screenComponents/customShipFunctions.h"
#include "screenComponents/impulseControls.h"
#include "screenComponents/missileTubeControls.h"
#include "screenComponents/radarView.h"
#include "screenComponents/sonarView.h"
#include "screenComponents/hullBackground.h"

#include "gui/gui2_button.h"
#include "gui/gui2_keyvaluedisplay.h"
#include "gui/gui2_label.h"
#include "gui/gui2_progressbar.h"
#include "gui/gui2_selector.h"
#include "gui/gui2_togglebutton.h"
#include <algorithm>
#include <cmath>

static constexpr float silent_margin = 0.95f;       // silent running stays this far under the speed that can be heard

// The impulse setting that nobody hears.
static float silentImpulse()
{
    return std::min(1.0f, passive_silent_speed * silent_margin / std::max(my_spaceship->impulse_max_speed, 1.0f));
}

static constexpr float ping_question_time = 4.0f;   // seconds to press Ping again in silent running

static const char* const active_sonar_on = "active_sonar_on";   // the button that scripts/sonar_system.lua shows while the sub pings by itself

static bool pingsByItself()
{
    const auto& functions = my_spaceship->custom_functions;
    return std::any_of(functions.begin(), functions.end(), [](const PlayerSpaceship::CustomShipFunction& function) { return function.name == active_sonar_on; });
}

static constexpr float hull_coolant = 4.0f;         // keeps the overpowered hull charger from heating up while it waits

static void setHullPower(bool on)
{
    my_spaceship->commandSetSystemPowerRequest(SYS_HullCharger, on ? PlayerSpaceship::hull_charger_min_power : 0.0f);
    my_spaceship->commandSetSystemCoolantRequest(SYS_HullCharger, on ? hull_coolant : 0.0f);
}

SinglePilotScreen::SinglePilotScreen(GuiContainer* owner)
: GuiOverlay(owner, "SINGLEPILOT_SCREEN", colorConfig.background)
{
    new GuiHullBackground(this);
    (new AlertLevelOverlay(this));

    // As on Weapons: the sonar is the picture, EE's radar over it adds the walls, the heading ring and the mouse.
    // 8 px larger than the radar because the compact sonar keeps a 4 px rim, so both use the same scale.
    sonar = (new GuiSonarView(this, "SINGLE_SONAR"))->setPalette(ESonarPalette::SeaGreen)->compact()->enableMemory();
    sonar->setPosition(0, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, 718);
    radar = new GuiRadarView(this, "SINGLE_RADAR", SpaceShip::sonar_wide, nullptr);
    radar->setPosition(0, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, 710);
    radar->overlayOnly(sonar->headingColor())->setBackgroundAlpha(0)->shortRange()->enableHeadingIndicators()->setStyle(GuiRadarView::Circular);
    radar->enableSeabedChart(true);
    auto steer = [](glm::vec2 position) {
        if (my_spaceship)
            my_spaceship->commandTargetRotation(vec2ToAngle(position - my_spaceship->getPosition()));
    };
    // Click a contact to target it, click or drag anywhere else to steer there.
    radar->setCallbacks(
        [this, steer](sp::io::Pointer::Button button, glm::vec2 position) {
            if (!my_spaceship)
                return;
            P<SpaceObject> contact = sonar->getMemory().closestTo(position, radar->getDistance() / 15.0f);
            if (contact)
                my_spaceship->commandSetTarget(contact);
            else
                steer(position);
        },
        steer, nullptr
    );

    (new GuiContactLegend(this))->setPosition(20, 395, sp::Alignment::TopLeft);    // the top corners are taken

    // Left: moving.
    GuiElement* engine_layout = new GuiElement(this, "ENGINE_LAYOUT");
    engine_layout->setPosition(20, 80, sp::Alignment::TopLeft)->setSize(100, 300)->setAttribute("layout", "horizontal");
    (new GuiImpulseControls(engine_layout, "IMPULSE"))->setSize(100, GuiElement::GuiSizeMax);
    silent_button = new GuiToggleButton(this, "SILENT_RUNNING", tr("singlepilot", "Silent running"), [](bool value) {
        if (!my_spaceship)
            return;
        my_spaceship->commandImpulse(value ? silentImpulse() : 0.0f);
        if (value && pingsByItself())
            my_spaceship->commandCustomFunction(active_sonar_on);
    });
    silent_button->setPosition(20, 20, sp::Alignment::TopLeft)->setSize(250, 50);

    // Left, below: the same torpedo controls as on Weapons.
    aim_dial = new AimLock(this, "MISSILE_AIM", radar, -90, 360 - 90, 0, [this](float value) {
        tube_controls->setMissileTargetAngle(value);
    });
    aim_dial->setPosition(0, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, 710 * bezel_width);
    tube_controls = new GuiMissileTubeControls(this, "MISSILE_TUBES");
    tube_controls->setPosition(20, -20, sp::Alignment::BottomLeft);
    radar->enableTargetProjections(tube_controls);
    GuiButton* auto_aim = new AimLockButton(tube_controls, "LOCK_AIM", tube_controls, aim_dial);
    auto_aim->setText(tr("singlepilot", "Auto aim"))->setTextSize(28)->setSize(200, 50)->setAttribute("margin", "0, 0, 0, 10");

    // Right: how well hidden, and looking around.
    GuiElement* status = new GuiElement(this, "STATUS");
    status->setPosition(-20, 80, sp::Alignment::TopRight)->setSize(250, 290)->setAttribute("layout", "vertical");
    noise_display = new GuiKeyValueDisplay(status, "NOISE", 0.35f, tr("singlepilot", "Noise"), "");
    cover_display = new GuiKeyValueDisplay(status, "COVER", 0.35f, tr("singlepilot", "Cover"), "");
    speed_display = new GuiKeyValueDisplay(status, "SPEED", 0.35f, tr("Speed"), "");
    hull_display = new GuiKeyValueDisplay(status, "HULL", 0.35f, tr("singlepilot", "Hull"), "");
    for(GuiKeyValueDisplay* display : {noise_display, cover_display, speed_display, hull_display})
        display->setTextSize(20)->setSize(GuiElement::GuiSizeMax, 40);
    range_selector = createSonarRangeSelector(status, "RANGE", [](int index, string value) {
        if (my_spaceship)
            my_spaceship->commandSetSonarRange(value.toFloat());
    });
    range_selector->setSize(GuiElement::GuiSizeMax, 50);
    ping_button = new GuiButton(status, "PING", tr("sonar", "Ping"), [this]() { pressPingButton(); });
    ping_button->setSize(GuiElement::GuiSizeMax, 50);
    cover_legend = new GuiLabel(status, "COVER_LEGEND", tr("singlepilot", "Blue: rock hides you from it"), 18);
    cover_legend->setSize(GuiElement::GuiSizeMax, 30);

    // Right, below: defending.
    GuiElement* hull = new GuiElement(this, "HULL_CHARGE_BOX");
    hull->setPosition(-20, -20, sp::Alignment::BottomRight)->setSize(250, 90)->setAttribute("layout", "vertical");
    hull_charge_bar = new GuiProgressbar(hull, "HULL_CHARGE", 0.0f, 1.0f, 0.0f);
    hull_charge_bar->setColor(glm::u8vec4(80, 220, 255, 128))->setSize(GuiElement::GuiSizeMax, 40);
    hull_button = new GuiButton(hull, "HULL_BUTTON", "", [this]() { pressHullButton(); });
    hull_button->setSize(GuiElement::GuiSizeMax, 50);

    alert_label = new GuiLabel(this, "ALERT", "", 35);
    alert_label->addBackground()->setPosition(0, 20, sp::Alignment::TopCenter)->setSize(620, 60)->hide();

    (new GuiCustomShipFunctions(this, singlePilot, ""))->setPosition(-20, 370, sp::Alignment::TopRight)->setSize(250, 300);
    (new GuiCommsOverlay(this))->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);   // so the GM can hail
}

void SinglePilotScreen::onDraw(sp::RenderTarget& renderer)
{
    if (my_spaceship)
    {
        radar->setDistance(my_spaceship->getSonarRange());
        range_selector->setSelectionIndex(range_selector->indexByValue(string(int(my_spaceship->getSonarRange()))));

        float speed = glm::length(my_spaceship->getVelocity());
        float reach = passiveReach(my_spaceship->getNoiseSpeed());
        noise_display->setValue(reach > 0.0f
            ? tr("singlepilot", "heard to {distance}").format({{"distance", string(reach / 1000.0f, 1) + DISTANCE_UNIT_1K}})
            : tr("singlepilot", "silent"));
        noise_display->setColor(reach > 0.0f ? glm::u8vec4(255, 190, 90, 255) : glm::u8vec4(130, 255, 160, 255));
        switch(sonar->getMemory().getCover())
        {
        case SonarMemoryLayer::ECover::Hidden:
            cover_display->setValue(tr("singlepilot", "behind rock"))->setColor(glm::u8vec4(130, 255, 160, 255));
            break;
        case SonarMemoryLayer::ECover::Exposed:
            cover_display->setValue(tr("singlepilot", "in the open"))->setColor(glm::u8vec4(255, 190, 90, 255));
            break;
        case SonarMemoryLayer::ECover::Unknown:
            cover_display->setValue(tr("singlepilot", "no enemy found"))->setColor(glm::u8vec4(255, 255, 255, 255));
            break;
        }
        cover_legend->setVisible(sonar->getMemory().getCover() != SonarMemoryLayer::ECover::Unknown);
        speed_display->setValue(tr("{value} {unit}/min").format({{"value", string(speed / 1000.0f * 60.0f, 1)}, {"unit", DISTANCE_UNIT_1K}}));
        hull_display->setValue(string(int(100.0f * my_spaceship->getHull() / std::max(my_spaceship->getHullMax(), 1.0f))) + "%");
        silent_button->setValue(!pingsByItself() && my_spaceship->impulse_request != 0.0f && std::abs(my_spaceship->impulse_request) <= silentImpulse() + 0.001f);

        aim_dial->setVisible(tube_controls->getManualAim());

        float charge = my_spaceship->getHullCharge();
        hull_charge_bar->setValue(charge);
        if (charge >= 1.0f)
        {
            hull_charge_bar->setText(tr("singlepilot", "Hull charged"));
            hull_button->setText(tr("singlepilot", "ELECTRIFY HULL"));
        }else if (my_spaceship->hull_charging)
        {
            hull_charge_bar->setText(tr("singlepilot", "Charging: {charge}%").format({{"charge", string(int(charge * 100.0f))}}));
            hull_button->setText(tr("singlepilot", "Cancel"));
        }else{
            hull_charge_bar->setText(tr("singlepilot", "Hull not charged"));
            hull_button->setText(tr("singlepilot", "Charge hull"));
        }
        if (!silent_button->getValue())
            ping_question_end = 0.0f;
        ping_button->setText(engine->getElapsedTime() < ping_question_end ? tr("singlepilot", "Ping anyway?") : tr("sonar", "Ping"));
        updateAlert();
    }
    GuiOverlay::onDraw(renderer);
}

void SinglePilotScreen::updateAlert()
{
    const bool pinged = engine->getElapsedTime() - sonar->getMemory().getPingTime() < SonarMemoryLayer::ping_alert_time;
    const bool asks = engine->getElapsedTime() < ping_question_end;
    if (my_spaceship->wall_contact_timer > 0.0f)
        alert_label->setText(tr("helms", "HULL CONTACT"))->setColor(glm::u8vec4(255, 190, 90, 255));
    else if (pinged && sonar->getMemory().wasSeen())
        alert_label->setText(tr("singlepilot", "{name} PINGED: IT SEES YOU").format({{"name", sonar->getMemory().getPinger().upper()}}))->setColor(glm::u8vec4(255, 90, 70, 255));
    else if (asks)
        alert_label->setText(tr("singlepilot", "Silent running: a ping gives you away"))->setColor(glm::u8vec4(255, 190, 90, 255));
    else
        alert_label->setText(tr("singlepilot", "{name} pinged: you stayed hidden").format({{"name", sonar->getMemory().getPinger()}}))->setColor(glm::u8vec4(130, 255, 160, 255));
    alert_label->setVisible(my_spaceship->wall_contact_timer > 0.0f || pinged || asks);
}

void SinglePilotScreen::onUpdate()
{
    if (!my_spaceship || !isVisible())
        return;

    auto angle = (keys.helms_turn_right.getValue() - keys.helms_turn_left.getValue()) * 5.0f;
    if (angle != 0.0f)
        my_spaceship->commandTargetRotation(my_spaceship->getRotation() + angle);
    if (keys.weapons_enemy_next_target.getDown())
        selectTarget(true);
    if (keys.weapons_next_target.getDown())
        selectTarget(false);
    auto aim_adjust = keys.weapons_aim_left.getValue() - keys.weapons_aim_right.getValue();
    if (aim_adjust != 0.0f)
    {
        aim_dial->setValue(aim_dial->getValue() - 5.0f * aim_adjust);
        tube_controls->setMissileTargetAngle(aim_dial->getValue());
    }
}

void SinglePilotScreen::selectTarget(bool enemies_only)
{
    P<SpaceObject> target = sonar->getMemory().next(my_spaceship->getTarget(), enemies_only);
    if (target)
        my_spaceship->commandSetTarget(target);
}

void SinglePilotScreen::pressPingButton()
{
    if (!my_spaceship)
        return;
    const float now = engine->getElapsedTime();
    if (silent_button->getValue() && now >= ping_question_end)
    {
        ping_question_end = now + ping_question_time;
        return;
    }
    ping_question_end = 0.0f;
    my_spaceship->commandSonarPing();
}

void SinglePilotScreen::pressHullButton()
{
    if (!my_spaceship)
        return;
    bool start = my_spaceship->getHullCharge() < 1.0f && !my_spaceship->hull_charging;
    if (my_spaceship->getHullCharge() >= 1.0f)
        my_spaceship->commandDischargeHull();
    else
        my_spaceship->commandChargeHull(start);
    setHullPower(start);
}
