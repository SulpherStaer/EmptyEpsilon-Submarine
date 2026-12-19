#ifndef CONTACT_TRACE_H
#define CONTACT_TRACE_H

#include "gui/gui2_element.h"
#include <functional>
#include <vector>

class GuiSonarView;

// Identifying a contact: fills the station with the scanned silhouette of the contact marked on the scope. Drawing a
// line around it that roughly fits calls on_traced.
class GuiContactTrace : public GuiElement
{
private:
    GuiSonarView* sonar;
    std::function<void()> on_traced;
    std::vector<glm::vec2> line;    // screen positions
    string hint;
    glm::vec2 middle{0.0f, 0.0f};   // of the silhouette, in the world
    float scale = 1.0f;             // pixels per world unit

    bool checkLine();       // sets the hint when the line doesn't fit
public:
    GuiContactTrace(GuiContainer* owner, GuiSonarView* sonar, std::function<void()> on_traced);

    void open();

    virtual void onDraw(sp::RenderTarget& renderer) override;
    virtual bool onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseUp(glm::vec2 position, sp::io::Pointer::ID id) override;
};

#endif//CONTACT_TRACE_H
