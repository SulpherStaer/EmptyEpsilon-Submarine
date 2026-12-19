#ifndef MAP_EDITOR_H
#define MAP_EDITOR_H

#include "gui/gui2_element.h"
#include <functional>
#include <utility>
#include <vector>

class GuiRadarView;
class GuiToggleButton;
class GuiButton;
class GuiLabel;
class GuiListbox;

// The GM's "Edit map" menu: draws, erases, selects and copies walls (ridges of the seabed). Lies over the GM's map while
// it is open and takes its left mouse button; the right one still moves the map.
class GuiMapEditor : public GuiElement
{
private:
    enum class Tool
    {
        Select,
        Copy,
        Draw,
        Line,
        Erase,
        Rocks
    };

    GuiRadarView* radar;
    Tool tool = Tool::Select;
    size_t shape = 0;                   // of a new wall: an index in wall_shapes
    std::vector<std::pair<Tool, GuiToggleButton*>> tool_buttons;
    std::vector<GuiToggleButton*> shape_buttons;
    GuiToggleButton* copy_button;
    GuiButton* delete_button;
    GuiLabel* hint;
    GuiListbox* picture_list;

    std::vector<glm::vec2> stroke;      // world positions the mouse passed since its button went down
    std::vector<float> edited;          // the seabed's features as the eraser leaves them, applied when the button goes up
    std::vector<float> rocks;           // the ones the next click places, around 0,0
    std::vector<float> selected_wall;   // a wall has no object to point at, so this holds its floats from seabed_features
    size_t grabbed_point = 0;           // where the dragged point begins in selected_wall; 0: the whole wall is dragged

    GuiToggleButton* addTool(GuiContainer* menu, Tool new_tool, const string& text);
    void setTool(Tool new_tool);
    void setShape(size_t new_shape);
    float pixelsPerUnit() const;
    float brushRadius() const;          // of the eraser, in world units: the same size on screen at every zoom
    size_t wallAt(glm::vec2 position) const;
    void grabWall(glm::vec2 position);
    bool isMoving() const;
    std::vector<float> movedWall() const;       // the selected wall as the drag in progress leaves it
    void eraseTo(glm::vec2 position);
    void finishErasing();
    void makeRocks();
    std::vector<float> rocksAt(glm::vec2 position) const;           // without those too close to a sub or creature
    std::vector<float> selectedWallAt(glm::vec2 position) const;    // the selected wall, moved with its middle to here
    void listPictures();
    void openPicture(const string& name);
    void savePicture();
    void drawWall(sp::RenderTarget& renderer, const std::vector<float>& features, size_t begin, glm::u8vec4 color, bool show_width) const;
public:
    GuiMapEditor(GuiRadarView* radar, std::function<void()> on_done);

    void open();
    void deleteSelected();

    virtual void onUpdate() override;
    virtual void onDraw(sp::RenderTarget& renderer) override;
    virtual bool onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseUp(glm::vec2 position, sp::io::Pointer::ID id) override;
};

#endif//MAP_EDITOR_H
