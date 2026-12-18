#include "playerInfo.h"
#include "gameGlobalInfo.h"
#include "mainScreen.h"
#include "main.h"
#include "epsilonServer.h"
#include "preferenceManager.h"
#include "soundManager.h"
#include "multiplayer_client.h"

#include "screenComponents/indicatorOverlays.h"
#include "screenComponents/selfDestructIndicator.h"
#include "screenComponents/globalMessage.h"
#include "screenComponents/jumpIndicator.h"
#include "screenComponents/commsOverlay.h"
#include "screenComponents/viewportMainScreen.h"
#include "screenComponents/radarView.h"
#include "screenComponents/sonarView.h"
#include "screenComponents/shipDestroyedPopup.h"
#include "screenComponents/impulseSound.h"

#include "gui/gui2_panel.h"
#include "gui/gui2_overlay.h"
#include "gui/gui2_keyvaluedisplay.h"
#include "gui/gui2_label.h"
#include "spaceObjects/missiles/missileWeapon.h"
#include <cmath>

#include <i18n.h>

static constexpr int max_tube_rows = 4;
static constexpr int max_torpedo_rows = 6;     // the sonar plots every torpedo; this many also get a countdown

ScreenMainScreen::ScreenMainScreen(RenderLayer* render_layer)
: GuiCanvas(render_layer)
{
    // Station background colour, so the area around the round sonar matches the Sonar station.
    new GuiOverlay(this, "", colorConfig.background);

    viewport = new GuiViewportMainScreen(this, "VIEWPORT");
    viewport->setPosition(0, 0, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);

    main_screen_radar = new GuiRadarView(viewport, "VIEWPORT_RADAR", nullptr);
    main_screen_radar->setStyle(GuiRadarView::CircularMasked)->setSize(200, 200)->setPosition(-20, 20, sp::Alignment::TopRight);

    tactical_radar = new GuiRadarView(this, "TACTICAL", nullptr);
    tactical_radar->setPosition(0, 0, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    tactical_radar->setRangeIndicatorStepSize(1000.0f)->shortRange()->enableCallsigns()->hide();
    // EE's long-range slot shows the instruments instead: active and passive sonar, and what each station would report.
    instruments = new GuiElement(this, "INSTRUMENTS");
    instruments->setPosition(0, 0, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    instruments->hide();
    sonar_view = new GuiSonarView(instruments, "MAIN_SONAR");
    sonar_view->enablePassive()->setPosition(0, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, GuiElement::GuiSizeMax);
    auto addReadout = [](GuiElement* column, const string& id, const string& key) {
        GuiKeyValueDisplay* display = new GuiKeyValueDisplay(column, id, 0.45f, key, "");
        display->setTextSize(20)->setSize(GuiElement::GuiSizeMax, 40);
        return display;
    };
    GuiElement* sub_column = new GuiElement(instruments, "SUB_READOUTS");
    sub_column->setPosition(20, 20, sp::Alignment::TopLeft)->setSize(250, 160)->setAttribute("layout", "vertical");
    heading_display = addReadout(sub_column, "HEADING", tr("Heading"));
    speed_display = addReadout(sub_column, "SPEED", tr("Speed"));
    hull_display = addReadout(sub_column, "HULL", tr("mainscreen", "Hull"));
    hull_charge_display = addReadout(sub_column, "HULL_CHARGE", tr("mainscreen", "Hull charge"));
    GuiElement* tube_column = new GuiElement(instruments, "TUBE_READOUTS");
    tube_column->setPosition(-20, 20, sp::Alignment::TopRight)->setSize(250, 200)->setAttribute("layout", "vertical");
    stock_display = addReadout(tube_column, "STOCK", tr("mainscreen", "Torpedoes"));
    for(int n = 0; n < max_tube_rows; n++)
        tube_displays.push_back(addReadout(tube_column, "TUBE_" + string(n), tr("mainscreen", "Tube {number}").format({{"number", string(n + 1)}})));
    GuiElement* torpedo_column = new GuiElement(instruments, "TORPEDO_READOUTS");
    torpedo_column->setPosition(-20, -20, sp::Alignment::BottomRight)->setSize(250, 240)->setAttribute("layout", "verticalbottom");
    for(int n = 0; n < max_torpedo_rows; n++)
        torpedo_displays.push_back(addReadout(torpedo_column, "TORPEDO_" + string(n), ""));
    wall_contact_label = new GuiLabel(instruments, "WALL_CONTACT", tr("helms", "HULL CONTACT"), 50);
    wall_contact_label->addBackground()->setPosition(0, 150, sp::Alignment::TopCenter)->setSize(450, 80)->hide();
    onscreen_comms = new GuiCommsOverlay(this);
    onscreen_comms->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax)->setVisible(false);

    new GuiShipDestroyedPopup(this);

    new GuiJumpIndicator(this);
    new GuiSelfDestructIndicator(this);
    new GuiGlobalMessage(this);
    (new GuiIndicatorOverlays(this))->hasGlobalMessage();

    keyboard_help = new GuiHelpOverlay(this, tr("hotkey_F1", "Keyboard Shortcuts"));

    for (auto binding : sp::io::Keybinding::listAllByCategory(tr("hotkey_menu", "Main Screen")))
        keyboard_general += tr("hotkey_F1", "{label}:\t{button}\n").format({{"label", binding->getLabel()}, {"button", binding->getHumanReadableKeyName(0)}});

    keyboard_help->setText(keyboard_general);

    if (PreferencesManager::get("music_enabled") != "0")
    {
        threat_estimate = new ThreatLevelEstimate();
        threat_estimate->setCallbacks([](){
            LOG(INFO) << "Switching to ambient music";
            soundManager->playMusicSet(findResources("music/ambient/*.ogg"));
        }, []() {
            LOG(INFO) << "Switching to combat music";
            soundManager->playMusicSet(findResources("music/combat/*.ogg"));
        });
    }

    // Initialize and play the impulse engine sound.
    impulse_sound = std::unique_ptr<ImpulseSound>( new ImpulseSound(PreferencesManager::get("impulse_sound_enabled", "2") != "0", true) );
}

void ScreenMainScreen::updateInstruments()
{
    heading_display->setValue(string(int(std::lround(my_spaceship->getHeading())) % 360));
    speed_display->setValue(tr("{value} {unit}/min").format({{"value", string(glm::length(my_spaceship->getVelocity()) / 1000.0f * 60.0f, 1)}, {"unit", DISTANCE_UNIT_1K}}));
    hull_display->setValue(string(int(100.0f * my_spaceship->getHull() / std::max(my_spaceship->getHullMax(), 1.0f))) + "%");
    float charge = my_spaceship->getHullCharge();
    hull_charge_display->setValue(charge >= 1.0f ? tr("mainscreen", "READY") : string(string(int(charge * 100.0f)) + "%"));
    wall_contact_label->setVisible(std::fmod(my_spaceship->wall_contact_timer, 0.5f) > 0.2f);

    int stock = 0;
    for(int type = 0; type < MW_Count; type++)
        stock += my_spaceship->weapon_storage[type];
    stock_display->setValue(string(stock));
    for(int n = 0; n < max_tube_rows; n++)
    {
        tube_displays[n]->setVisible(n < my_spaceship->weapon_tube_count);
        WeaponTube& tube = my_spaceship->weapon_tube[n];
        if (tube.isLoaded())
            tube_displays[n]->setValue(tr("mainscreen", "ready"));
        else if (tube.isLoading())
            tube_displays[n]->setValue(tr("mainscreen", "loading {progress}%").format({{"progress", string(int(tube.getLoadProgress() * 100.0f))}}));
        else
            tube_displays[n]->setValue(tr("mainscreen", "empty"));
    }

    size_t row = 0;
    foreach(SpaceObject, obj, space_object_list)
    {
        P<MissileWeapon> torpedo = obj;
        if (!torpedo || torpedo->owner_id != my_spaceship->getMultiplayerId() || row == torpedo_displays.size())
            continue;
        torpedo_displays[row]->setKey(torpedo->isHoming() ? tr("mainscreen", "Homing in") : tr("mainscreen", "Running"));
        torpedo_displays[row]->setValue(tr("mainscreen", "{seconds} s left").format({{"seconds", string(int(torpedo->getLifetime() * torpedo->category_modifier))}}));
        torpedo_displays[row]->show();
        row++;
    }
    for(; row < torpedo_displays.size(); row++)
        torpedo_displays[row]->hide();
}

void ScreenMainScreen::destroy()
{
    if (threat_estimate)
        threat_estimate->destroy();
    PObject::destroy();
}

void ScreenMainScreen::update(float delta)
{
    if (keys.escape.getDown())
    {
        soundManager->stopMusic();
        impulse_sound->stop();
        destroy();
        returnToShipSelection(getRenderLayer());
    }
    if (keys.help.getDown())
    {
        // Toggle keyboard help.
        keyboard_help->frame->setVisible(!keyboard_help->frame->isVisible());
    }
    if (keys.pause.getDown())
    {
        if (game_server)
            engine->setGameSpeed(0.0);
    }

    if (game_client && game_client->getStatus() == GameClient::Disconnected)
    {
        soundManager->stopMusic();
        impulse_sound->stop();
        destroy();
        disconnectFromServer();
        returnToMainMenu(getRenderLayer());
        return;
    }

    if (my_spaceship)
    {
        switch(my_spaceship->main_screen_setting)
        {
        case MSS_Front:
        case MSS_Back:
        case MSS_Left:
        case MSS_Right:
        case MSS_Target:
            viewport->show();
            tactical_radar->hide();
            instruments->hide();
            break;
        case MSS_Tactical:
            viewport->hide();
            tactical_radar->show();
            instruments->hide();
            break;
        case MSS_LongRange:
            viewport->hide();
            tactical_radar->hide();
            instruments->show();
            updateInstruments();
            break;
        }

        switch(my_spaceship->main_screen_overlay)
        {
        case MSO_ShowComms:
            onscreen_comms->clearElements();
            onscreen_comms->show();
            break;
        case MSO_HideComms:
            onscreen_comms->clearElements();
            onscreen_comms->hide();
            break;
        }

        // Update impulse sound volume and pitch.
        impulse_sound->update(delta);
    } else {
        // If we're not the player ship (ie. we exploded), don't play impulse
        // engine sounds.
        impulse_sound->stop();
    }

    if (my_spaceship)
    {
        if (keys.mainscreen_forward.getDown())
            my_spaceship->commandMainScreenSetting(MSS_Front);
        if (keys.mainscreen_left.getDown())
            my_spaceship->commandMainScreenSetting(MSS_Left);
        if (keys.mainscreen_right.getDown())
            my_spaceship->commandMainScreenSetting(MSS_Right);
        if (keys.mainscreen_back.getDown())
            my_spaceship->commandMainScreenSetting(MSS_Back);
        if (keys.mainscreen_target.getDown())
            my_spaceship->commandMainScreenSetting(MSS_Target);
        if (keys.mainscreen_tactical_radar.getDown())
            my_spaceship->commandMainScreenSetting(MSS_Tactical);
        if (keys.mainscreen_long_range_radar.getDown())
            my_spaceship->commandMainScreenSetting(MSS_LongRange);
        if (keys.mainscreen_first_person.getDown())
            viewport->first_person = !viewport->first_person;
    }
}

bool ScreenMainScreen::onPointerDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    if (GuiCanvas::onPointerDown(button, position, id))
        return true;
    if (!my_spaceship)
        return false;

    if (button == sp::io::Pointer::Button::Touch && id != sp::io::Pointer::mouse)
    {
        // When the radar is up, clicking 'inside' toggles (middle mouse),
        // 'outside' closes (Left mouse).
        auto check_radar = [position](const auto& radar)
        {
            auto size = radar.getRect().size;
            auto radius = std::min(size.x, size.y) / 2.f;
            if (glm::length(position - radar.getCenterPoint()) < radius)
                return sp::io::Pointer::Button::Middle;

            return sp::io::Pointer::Button::Left;
        };

        switch (my_spaceship->main_screen_setting)
        {
        case MSS_Tactical:
            button = check_radar(*tactical_radar);
            break;
        case MSS_LongRange:
            button = check_radar(*sonar_view);
            break;
        default:
            // Tapping the radar brings it up (middle mouse)
            if (main_screen_radar->getRect().contains(position))
                button = sp::io::Pointer::Button::Middle;
            else
            {
                // Split screen in two - tapping left rotates left (as if left mouse), and right... right.
                if (position.x < viewport->getCenterPoint().x)
                    button = sp::io::Pointer::Button::Left;
                else
                    button = sp::io::Pointer::Button::Right;
            }
        }
    }

    switch(button)
    {
    case sp::io::Pointer::Button::Left:
        [[fallthrough]];
    case sp::io::Pointer::Button::Touch:
        switch(my_spaceship->main_screen_setting)
        {
        case MSS_Front: my_spaceship->commandMainScreenSetting(MSS_Left); break;
        case MSS_Left: my_spaceship->commandMainScreenSetting(MSS_Back); break;
        case MSS_Back: my_spaceship->commandMainScreenSetting(MSS_Right); break;
        case MSS_Right: my_spaceship->commandMainScreenSetting(MSS_Front); break;
        case MSS_LongRange: break;  // a stray click must not swap the instruments for the 3D view
        default: my_spaceship->commandMainScreenSetting(MSS_Front); break;
        }
        break;
    case sp::io::Pointer::Button::Right:
        switch(my_spaceship->main_screen_setting)
        {
        case MSS_Front: my_spaceship->commandMainScreenSetting(MSS_Right); break;
        case MSS_Right: my_spaceship->commandMainScreenSetting(MSS_Back); break;
        case MSS_Back: my_spaceship->commandMainScreenSetting(MSS_Left); break;
        case MSS_Left: my_spaceship->commandMainScreenSetting(MSS_Front); break;
        case MSS_LongRange: break;  // a stray click must not swap the instruments for the 3D view
        default: my_spaceship->commandMainScreenSetting(MSS_Front); break;
        }
        break;
    case sp::io::Pointer::Button::Middle:
        switch(my_spaceship->main_screen_setting)
        {
        default:
            if (gameGlobalInfo->allow_main_screen_tactical_radar)
                my_spaceship->commandMainScreenSetting(MSS_Tactical);
            else if (gameGlobalInfo->allow_main_screen_long_range_radar)
                my_spaceship->commandMainScreenSetting(MSS_LongRange);
            break;
        case MSS_Tactical:
            if (gameGlobalInfo->allow_main_screen_long_range_radar)
                my_spaceship->commandMainScreenSetting(MSS_LongRange);
            break;
        case MSS_LongRange:
            if (gameGlobalInfo->allow_main_screen_tactical_radar)
                my_spaceship->commandMainScreenSetting(MSS_Tactical);
            break;
        }
        break;
    default:
        break;
    }
    return true;
}
