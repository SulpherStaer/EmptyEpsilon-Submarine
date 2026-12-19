#include <i18n.h>
#include "playerInfo.h"
#include "gameGlobalInfo.h"
#include "weaponsScreen.h"
#include "preferenceManager.h"

#include "screenComponents/missileTubeControls.h"
#include "screenComponents/aimLock.h"
#include "screenComponents/beamFrequencySelector.h"
#include "screenComponents/beamTargetSelector.h"
#include "screenComponents/powerDamageIndicator.h"
#include "screenComponents/shieldFreqencySelect.h"
#include "screenComponents/shieldsEnableButton.h"
#include "screenComponents/alertOverlay.h"
#include "screenComponents/customShipFunctions.h"
#include "screenComponents/sonarView.h"

#include "gui/gui2_rotationdial.h"
#include "gui/gui2_label.h"
#include "gui/gui2_image.h"
#include "gui/gui2_keyvaluedisplay.h"
#include "gui/gui2_button.h"
#include "gui/gui2_progressbar.h"
#include "gui/gui2_togglebutton.h"


WeaponsScreen::WeaponsScreen(GuiContainer* owner)
: GuiOverlay(owner, "WEAPONS_SCREEN", colorConfig.background)
{
    // Render the radar shadow and background decorations.
    (new GuiImage(this, "BACKGROUND_GRADIENT", "gui/background/gradient.png"))->setPosition(glm::vec2(0, 0), sp::Alignment::Center)->setSize(1200, 900);

    background_crosses = new GuiOverlay(this, "BACKGROUND_CROSSES", glm::u8vec4{255,255,255,255});
    background_crosses->setTextureTiled("gui/background/crosses.png");

    // Render the alert level color overlay.
    (new AlertLevelOverlay(this));

    // The sonar is the picture; EE's radar on top of it only adds the heading ring and aim arcs.
    // 8 px larger than the radar because the compact sonar keeps a 4 px rim, so both use the same scale.
    sonar = (new GuiSonarView(this, "WEAPONS_SONAR"))->setPalette(ESonarPalette::Red)->compact()->showTarget();
    sonar->setPosition(0, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, 808);
    radar = new GuiRadarView(this, "HELMS_RADAR", 20000.0f, nullptr);
    radar->setPosition(0, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, 800);
    radar->overlayOnly(sonar->headingColor())->setBackgroundAlpha(0)->shortRange()->enableHeadingIndicators()->setStyle(GuiRadarView::Circular);
    radar->setCallbacks(
        [this](sp::io::Pointer::Button button, glm::vec2 position) {
            // About 20 px around the click, whatever the sonar range.
            if (my_spaceship)
                my_spaceship->commandSetTarget(sonar->contactAt(position, radar->getDistance() / 20.0f));
        }, nullptr, nullptr
    );

    createSonarRangeSelector(this, "WEAPONS_RANGE", [this](int index, string value) {
        sonar->setRange(value.toFloat());
    })->setPosition(-20, 70, sp::Alignment::TopRight)->setSize(250, 50);
    sonar->setRange(6000.0f);   // the selector starts on Medium

    new GuiContactLegend(this);

    missile_aim = new AimLock(this, "MISSILE_AIM", radar, -90, 360 - 90, 0, [this](float value){
        tube_controls->setMissileTargetAngle(value);
    });
    missile_aim->setPosition(0, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, 850);

    tube_controls = new GuiMissileTubeControls(this, "MISSILE_TUBES");
    tube_controls->setPosition(20, -20, sp::Alignment::BottomLeft);
    radar->enableTargetProjections(tube_controls);

    lock_aim = new AimLockButton(this, "LOCK_AIM", tube_controls, missile_aim);
    lock_aim->setPosition(250, 20, sp::Alignment::TopCenter)->setSize(130, 50);

    beam_info_box = nullptr;
    shield_controls = nullptr;
    if (gameGlobalInfo->use_beam_shield_frequencies || gameGlobalInfo->use_system_damage)
    {
        beam_info_box = new GuiElement(this, "BEAM_INFO_BOX");
        beam_info_box->setPosition(-20, -120, sp::Alignment::BottomRight)->setSize(280, 150);
        (new GuiLabel(beam_info_box, "BEAM_INFO_LABEL", tr("Beam info"), 30))->addBackground()->setSize(GuiElement::GuiSizeMax, 50);
        (new GuiPowerDamageIndicator(beam_info_box, "", SYS_BeamWeapons, sp::Alignment::CenterLeft))->setSize(GuiElement::GuiSizeMax, 50);
        (new GuiBeamFrequencySelector(beam_info_box, "BEAM_FREQUENCY_SELECTOR"))->setPosition(0, 0, sp::Alignment::BottomRight)->setSize(GuiElement::GuiSizeMax, 50);
        (new GuiBeamTargetSelector(beam_info_box, "BEAM_TARGET_SELECTOR"))->setPosition(0, -50, sp::Alignment::BottomRight)->setSize(GuiElement::GuiSizeMax, 50);

        if (!gameGlobalInfo->use_beam_shield_frequencies)
        {   //If we do have system damage, but no shield frequencies, we can partially overlap this with the shield button.
            //So move the beam configuration a bit down.
            beam_info_box->setPosition(-20, -50, sp::Alignment::BottomRight);
        }
    }

    auto stats = new GuiElement(this, "WEAPONS_STATS");
    stats->setPosition(20, 100, sp::Alignment::TopLeft)->setSize(240, 120)->setAttribute("layout", "vertical");

    energy_display = new GuiKeyValueDisplay(stats, "ENERGY_DISPLAY", 0.45, tr("Energy"), "");
    energy_display->setIcon("gui/icons/energy")->setTextSize(20)->setSize(240, 40);
    front_shield_display = new GuiKeyValueDisplay(stats, "FRONT_SHIELD_DISPLAY", 0.45, tr("shields","Front"), "");
    front_shield_display->setIcon("gui/icons/shields-fore")->setTextSize(20)->setSize(240, 40);
    rear_shield_display = new GuiKeyValueDisplay(stats, "REAR_SHIELD_DISPLAY", 0.45, tr("shields", "Rear"), "");
    rear_shield_display->setIcon("gui/icons/shields-aft")->setTextSize(20)->setSize(240, 40);

    if (gameGlobalInfo->use_beam_shield_frequencies)
    {
        //The shield frequency selection includes a shield enable button.
        shield_controls = (new GuiShieldFrequencySelect(this, "SHIELD_FREQ"))->setPosition(-20, -20, sp::Alignment::BottomRight)->setSize(280, 100);
    }else{
        shield_controls = (new GuiShieldsEnableButton(this, "SHIELDS_ENABLE"))->setPosition(-20, -20, sp::Alignment::BottomRight)->setSize(280, 50);
    }

    // Above the beam and shield boxes, for ships that have those.
    hull_charge_box = new GuiElement(this, "HULL_CHARGE_BOX");
    hull_charge_box->setPosition(-20, -220, sp::Alignment::BottomRight)->setSize(280, 150)->setAttribute("layout", "vertical");
    hull_charge_bar = new GuiProgressbar(hull_charge_box, "HULL_CHARGE", 0.0f, 1.0f, 0.0f);
    hull_charge_bar->setColor(glm::u8vec4(80, 220, 255, 128))->setSize(GuiElement::GuiSizeMax, 50);
    hull_charge_button = new GuiToggleButton(hull_charge_box, "HULL_CHARGE_BUTTON", tr("weapons", "Charge hull"), [](bool value) {
        if (my_spaceship)
            my_spaceship->commandChargeHull(value);
    });
    hull_charge_button->setSize(GuiElement::GuiSizeMax, 50);
    hull_discharge_button = new GuiButton(hull_charge_box, "HULL_DISCHARGE_BUTTON", tr("weapons", "Electrify hull"), []() {
        if (my_spaceship)
            my_spaceship->commandDischargeHull();
    });
    hull_discharge_button->setSize(GuiElement::GuiSizeMax, 50);

    (new GuiCustomShipFunctions(this, weaponsOfficer, ""))->setPosition(-20, 120, sp::Alignment::TopRight)->setSize(250, GuiElement::GuiSizeMax);
}

void WeaponsScreen::onDraw(sp::RenderTarget& renderer)
{
    if (my_spaceship)
    {
        radar->setDistance(sonar->getRange());
        energy_display->setValue(string(int(my_spaceship->energy_level)));
        if (beam_info_box)
            beam_info_box->setVisible(my_spaceship->hasBeamWeapons());
        if (shield_controls)
            shield_controls->setVisible(my_spaceship->hasSystem(SYS_FrontShield));
        front_shield_display->setValue(string(my_spaceship->getShieldPercentage(0)) + "%");
        if (my_spaceship->hasSystem(SYS_FrontShield))
        {
            front_shield_display->show();
        } else {
            front_shield_display->hide();
        }
        rear_shield_display->setValue(string(my_spaceship->getShieldPercentage(1)) + "%");
        if (my_spaceship->hasSystem(SYS_RearShield))
        {
            rear_shield_display->show();
        } else {
            rear_shield_display->hide();
        }
        missile_aim->setVisible(tube_controls->getManualAim());

        float charge = my_spaceship->getHullCharge();
        string status = tr("weapons", "Hull charge: {charge}%").format({{"charge", string(int(charge * 100.0f))}});
        if (charge >= 1.0f)
            status = tr("weapons", "Hull charge: READY");
        else if (!my_spaceship->isHullChargerPowered())
            status = tr("weapons", "Hull: needs {power}% power").format({{"power", string(int(std::lround(PlayerSpaceship::hull_charger_min_power * 100.0f)))}});
        hull_charge_bar->setValue(charge)->setText(status);
        hull_charge_button->setValue(my_spaceship->hull_charging)->setEnable(my_spaceship->isHullChargerPowered());
        hull_discharge_button->setEnable(charge >= 1.0f);
    }
    GuiOverlay::onDraw(renderer);
}

void WeaponsScreen::onUpdate()
{
    if (my_spaceship && isVisible())
    {
        for(bool enemies_only : {true, false})
        {
            if (!(enemies_only ? keys.weapons_enemy_next_target : keys.weapons_next_target).getDown())
                continue;
            P<SpaceObject> target = sonar->nextTarget(my_spaceship->getTarget(), enemies_only);
            if (target)
                my_spaceship->commandSetTarget(target);
        }
        auto aim_adjust = keys.weapons_aim_left.getValue() - keys.weapons_aim_right.getValue();
        if (aim_adjust != 0.0f)
        {
            missile_aim->setValue(missile_aim->getValue() - 5.0f * aim_adjust);
            tube_controls->setMissileTargetAngle(missile_aim->getValue());
        }
    }
}
