#include <i18n.h>
#include "contactTrace.h"
#include "main.h"
#include "random.h"
#include "sonarView.h"
#include "gui/gui2_button.h"
#include <algorithm>
#include <limits>

static constexpr float picture_radius = 370.0f;     // pixels
static constexpr float contact_share = 0.35f;       // of the picture that the contact takes up, at most
static constexpr float contact_shift = 0.35f;       // of the picture's radius: how far from its middle the contact can be
static constexpr float most_zoom = 8.0f;            // times the scope; more shows a small contact as a few blocks
static constexpr float shortest_line = 100.0f;      // pixels; anything shorter is a slip of the hand

// Whether position lies inside the line, closed from its last point to its first.
static bool isInside(const std::vector<glm::vec2>& line, glm::vec2 position)
{
    bool inside = false;    // an odd number of edges to its right
    for(size_t index = 0; index < line.size(); index++)
    {
        glm::vec2 from = line[index];
        glm::vec2 to = line[(index + 1) % line.size()];
        if ((from.y > position.y) != (to.y > position.y) && position.x < from.x + (to.x - from.x) * (position.y - from.y) / (to.y - from.y))
            inside = !inside;
    }
    return inside;
}

GuiContactTrace::GuiContactTrace(GuiContainer* owner, GuiSonarView* sonar, std::function<void()> on_traced)
: GuiElement(owner, "CONTACT_TRACE"), sonar(sonar), on_traced(on_traced)
{
    setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    (new GuiButton(this, "CONTACT_TRACE_CANCEL", tr("sonar", "Cancel"), [this]() {
        hide();
    }))->setPosition(0, -30, sp::Alignment::BottomCenter)->setSize(250, 50);
    hide();
}

void GuiContactTrace::open()
{
    if (!sonar->takeRegion())
        return;
    glm::vec2 low(std::numeric_limits<float>::max());
    glm::vec2 high(std::numeric_limits<float>::lowest());
    for(const SeabedObject& disc : sonar->silhouetteDiscs())
    {
        low = glm::min(low, disc.position - disc.radius);
        high = glm::max(high, disc.position + disc.radius);
    }
    const float half_size = std::max(high.x - low.x, high.y - low.y) * 0.5f;
    scale = std::min(picture_radius * contact_share / half_size, sonar->getShownScale() * most_zoom);
    contact_size = half_size * scale;
    const float angle = random(0.0f, 360.0f);
    middle = (low + high) * 0.5f + vec2FromAngle(angle) * random(0.0f, contact_shift) * picture_radius / scale;
    line.clear();
    hint = "";
    show();
}

void GuiContactTrace::onDraw(sp::RenderTarget& renderer)
{
    renderer.fillRect(rect, glm::u8vec4(0, 0, 0, 235));
    sonar->drawRegion(renderer, getCenterPoint(), middle, scale, picture_radius);
    renderer.drawCircleOutline(getCenterPoint(), picture_radius, 2.0f, sonar->headingColor());
    if (line.size() > 1)
        renderer.drawLine(line, glm::u8vec4(255, 255, 255, 255));
    renderer.drawText(sp::Rect(rect.position.x, rect.position.y + 30.0f, rect.size.x, 50.0f),
        hint != "" ? hint : tr("sonar", "Find the contact and draw a line around its shape"), sp::Alignment::Center, 30, bold_font);
}

// The line has to hold most of the silhouette, and not much water that is far from it.
bool GuiContactTrace::checkLine()
{
    const float least_covered = 0.8f;       // of the silhouette
    const float most_water = 0.33f;         // of what is inside the line; a circle around a long shape holds more
    const float near_margin = std::max(contact_size * 0.25f, 20.0f);
    const float step = 5.0f;

    std::vector<SeabedObject> discs = sonar->silhouetteDiscs();
    for(SeabedObject& disc : discs)
    {
        disc.position = getCenterPoint() + (disc.position - middle) * scale;
        disc.radius *= scale;
    }
    glm::vec2 low = line.front();
    glm::vec2 high = line.front();
    auto include = [&low, &high](glm::vec2 point, float margin) {
        low = glm::min(low, point - margin);
        high = glm::max(high, point + margin);
    };
    for(glm::vec2 point : line)
        include(point, 0.0f);
    for(const SeabedObject& disc : discs)
        include(disc.position, disc.radius);

    int shape_cells = 0, covered_cells = 0, inside_cells = 0, water_cells = 0;
    for(float y = low.y; y <= high.y; y += step)
    {
        for(float x = low.x; x <= high.x; x += step)
        {
            glm::vec2 position(x, y);
            float distance = picture_radius * 10.0f;   // to the edge of the silhouette, negative inside
            for(const SeabedObject& disc : discs)
                distance = std::min(distance, glm::distance(position, disc.position) - disc.radius);
            bool inside = isInside(line, position);
            shape_cells += distance <= 0.0f;
            covered_cells += inside && distance <= 0.0f;
            inside_cells += inside;
            water_cells += inside && distance > near_margin;
        }
    }
    if (float(covered_cells) < least_covered * float(shape_cells))
        hint = tr("sonar", "Part of the contact is outside your line. Try again");
    else if (float(water_cells) > most_water * float(inside_cells))
        hint = tr("sonar", "Too wide: follow the shape more closely. Try again");
    else
        return true;
    return false;
}

bool GuiContactTrace::onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    line = {position};
    hint = "";
    return true;
}

void GuiContactTrace::onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id)
{
    if (!line.empty() && glm::distance(position, line.back()) > 3.0f)
        line.push_back(position);
}

void GuiContactTrace::onMouseUp(glm::vec2 position, sp::io::Pointer::ID id)
{
    float length = 0.0f;
    for(size_t index = 1; index < line.size(); index++)
        length += glm::distance(line[index - 1], line[index]);
    if (length < shortest_line)
    {
        line.clear();
        return;
    }
    if (!checkLine())
        return;
    hide();
    on_traced();
}
