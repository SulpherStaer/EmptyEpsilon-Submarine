#include <i18n.h>
#include "indicatorOverlays.h"
#include "playerInfo.h"
#include "gameGlobalInfo.h"

#include "gui/gui2_overlay.h"
#include "gui/gui2_label.h"
#include "gui/gui2_panel.h"
#include "gui/gui2_button.h"

GuiIndicatorOverlays::GuiIndicatorOverlays(GuiContainer* owner)
: GuiElement(owner, "INDICATOR_OVERLAYS")
{
    setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);

    hull_hit_overlay = new GuiOverlay(this, "HULL_HIT", glm::u8vec4(255, 0, 0, 0));
    pause_overlay = new GuiOverlay(this, "PAUSE", glm::u8vec4(0, 0, 0, 128));
    (new GuiPanel(pause_overlay, "PAUSE_BOX"))->setPosition(0, 0, sp::Alignment::Center)->setSize(500, 100);
    (new GuiLabel(pause_overlay, "PAUSE_LABEL", tr("Game Paused"), 70))->setPosition(0, 0, sp::Alignment::Center)->setSize(500, 100);
    if (game_server)
    {
        (new GuiButton(pause_overlay, "PAUSE_RESUME", tr("Unpause"), []() {
            engine->setGameSpeed(1.0);
        }))->setPosition(0, 75, sp::Alignment::Center)->setSize(500, 50);
    }

    victory_overlay = new GuiOverlay(this, "VICTORY", glm::u8vec4(0, 0, 0, 128));
    victory_panel = new GuiPanel(victory_overlay, "VICTORY_BOX");
    victory_panel->setPosition(0, 0, sp::Alignment::Center)->setSize(500, 100);
    victory_label = new GuiLabel(victory_panel, "VICTORY_LABEL", "...", 70);
    victory_label->setPosition(0, 0, sp::Alignment::Center)->setSize(GuiSizeMax, GuiSizeMax);
}

void GuiIndicatorOverlays::onDraw(sp::RenderTarget& renderer)
{
    if (my_spaceship)
    {
        drawAlertLevel(renderer);

        hull_hit_overlay->setAlpha(128 * (my_spaceship->hull_damage_indicator / 1.5f));
    }else{
        hull_hit_overlay->setAlpha(0);
    }

    if (engine->getGameSpeed() == 0.0f)
    {
        if (gameGlobalInfo->getVictoryFactionId() < 0)
        {
            pause_overlay->show();
            victory_overlay->hide();
        }else{
            pause_overlay->hide();
            victory_overlay->show();
            if (gameGlobalInfo->global_message_timeout > 0.0f && has_global_message) {
                victory_panel->setPosition(0, 30, sp::Alignment::TopCenter);
            } else {
                victory_panel->setPosition(0, 0, sp::Alignment::Center);
            }

            EFactionVsFactionState fvf_state = FVF_Neutral;
            if (my_spaceship)
            {
                fvf_state = FactionInfo::getState(gameGlobalInfo->getVictoryFactionId(), my_spaceship->getFactionId());
            }
            switch(fvf_state)
            {
            case FVF_Enemy:
                victory_label->setText(tr("Defeat!"));
                break;
            case FVF_Friendly:
                victory_label->setText(tr("Victory!"));
                break;
            case FVF_Neutral:
                if (factionInfo[gameGlobalInfo->getVictoryFactionId()])
                    victory_label->setText(tr("{faction} wins").format({{"faction", factionInfo[gameGlobalInfo->getVictoryFactionId()]->getLocaleName()}}));
                break;
            }
        }
    }else{
        pause_overlay->hide();
        victory_overlay->hide();
    }
}

bool GuiIndicatorOverlays::onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    if (pause_overlay->isVisible() || victory_overlay->isVisible())
        return true;
    return false;
}

void GuiIndicatorOverlays::drawAlertLevel(sp::RenderTarget& renderer)
{
    glm::u8vec4 multiply_color{255,255,255,255};

    switch(my_spaceship->alert_level)
    {
    case AL_RedAlert:
        multiply_color = glm::u8vec4(255, 192, 192, 255);
        break;
    case AL_YellowAlert:
        multiply_color = glm::u8vec4(255, 255, 192, 255);
        break;
    case AL_Normal:
    default:
        return;
    }

    renderer.drawRectColorMultiply(rect, multiply_color);
}
