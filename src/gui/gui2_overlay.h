#ifndef GUI2_OVERLAY_H
#define GUI2_OVERLAY_H

#include "gui2_element.h"

class GuiOverlay : public GuiElement
{
private:
    glm::u8vec4 color;
public:
    GuiOverlay(GuiContainer* owner, string id, glm::u8vec4 color);

    virtual void onDraw(sp::RenderTarget& renderer) override;

    GuiOverlay* setColor(glm::u8vec4 color);
    GuiOverlay* setAlpha(int alpha);
};

#endif//GUI2_OVERLAY_H
