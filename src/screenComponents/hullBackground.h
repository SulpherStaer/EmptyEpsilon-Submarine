#ifndef HULL_BACKGROUND_H
#define HULL_BACKGROUND_H

#include "gui/gui2_element.h"

// The steel hull behind a station or menu, lit by a lamp in the colour of the station's theme.
// Its pictures come from submarine/tools/make_hull_images.py.
class GuiHullBackground : public GuiElement
{
public:
    GuiHullBackground(GuiContainer* owner);

    virtual void onDraw(sp::RenderTarget& renderer) override;
};

// The tint for a steel picture: steel under a lamp in the colour of the theme's background.
glm::u8vec4 steelColor();

// The bolted steel ring around a round scope of this radius, with a lit inner edge.
void drawBezel(sp::RenderTarget& renderer, glm::vec2 center, float radius, glm::u8vec4 lamp);

// How far the steel of the ring reaches, in scope radii.
static constexpr float bezel_width = 1.10f;

#endif//HULL_BACKGROUND_H
