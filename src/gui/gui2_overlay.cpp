#include "engine.h"
#include "gui2_overlay.h"

GuiOverlay::GuiOverlay(GuiContainer* owner, string id, glm::u8vec4 color)
: GuiElement(owner, id), color(color)
{
    setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
}

void GuiOverlay::onDraw(sp::RenderTarget& renderer)
{
    if (color.a > 0)
    {
        renderer.fillRect(rect, color);
    }
}

GuiOverlay* GuiOverlay::setColor(glm::u8vec4 color)
{
    this->color = color;
    return this;
}

GuiOverlay* GuiOverlay::setAlpha(int alpha)
{
    color.a = std::max(0, std::min(255, alpha));
    return this;
}

