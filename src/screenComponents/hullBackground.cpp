#include "hullBackground.h"
#include "main.h"
#include <algorithm>
#include <cmath>

static constexpr float hull_tile = 900.0f;      // a tile is as high as the screen, whatever the size of its picture
static constexpr float bezel_reach = 1.16f;     // scope radii from the centre to the edge of the picture, its shadow included
static constexpr float lamp_strength = 0.35f;   // 0: grey steel, 1: steel in the theme's colour

// Steel under a lamp in the colour of the theme's background.
static glm::u8vec4 steelColor()
{
    const glm::u8vec4 theme = colorConfig.background;
    const float brightest = float(std::max({theme.r, theme.g, theme.b, uint8_t(1)}));
    auto lit = [brightest](uint8_t channel) {
        return uint8_t(255.0f * (1.0f - lamp_strength + lamp_strength * float(channel) / brightest));
    };
    return {lit(theme.r), lit(theme.g), lit(theme.b), 255};
}

GuiHullBackground::GuiHullBackground(GuiContainer* owner)
: GuiElement(owner, "HULL_BACKGROUND")
{
    setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
}

void GuiHullBackground::onDraw(sp::RenderTarget& renderer)
{
    // One tile in the middle, so the frames stand at equal distances left and right of it.
    const float middle = getCenterPoint().x - hull_tile * 0.5f;
    const float first = middle - std::ceil(std::max(middle - rect.position.x, 0.0f) / hull_tile) * hull_tile;
    for(float y = rect.position.y; y < rect.position.y + rect.size.y; y += hull_tile)
    {
        for(float x = first; x < rect.position.x + rect.size.x; x += hull_tile)
            renderer.drawStretched(sp::Rect(x, y, hull_tile, hull_tile), "gui/background/hull.png", steelColor());
    }
    renderer.drawStretched(rect, "gui/background/hullShade.png");
}

void drawBezel(sp::RenderTarget& renderer, glm::vec2 center, float radius, glm::u8vec4 lamp)
{
    const float size = radius * bezel_reach * 2.0f;
    renderer.drawSprite("gui/bezel.png", center, size, steelColor());
    renderer.drawSprite("gui/bezelLight.png", center, size, lamp);
}
