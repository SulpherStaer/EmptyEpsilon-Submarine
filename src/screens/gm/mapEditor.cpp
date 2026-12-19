#include "mapEditor.h"
#include "gameGlobalInfo.h"
#include "random.h"
#include "seabed.h"
#include "screenComponents/radarView.h"
#include "spaceObjects/spaceship.h"

#include "gui/gui2_togglebutton.h"
#include "gui/gui2_listbox.h"
#include "gui/gui2_label.h"
#include <algorithm>
#include <cmath>

static constexpr float brush_pixels = 15.0f;
static constexpr float handle_pixels = 7.0f;            // of a selected wall's points
static constexpr float rock_field_radius = 8000.0f;     // world units
static const glm::u8vec4 blocking_color(235, 140, 60, 255);
static const glm::u8vec4 passable_color(120, 190, 220, 255);
static const glm::u8vec4 marked_color(255, 230, 80, 255);
static const glm::u8vec4 erase_color(255, 90, 70, 255);

class WallShape
{
public:
    string name;
    float height;       // a seabed height: from seabed_listener_height up it stops a sub
    float width;        // world units; the slope is as long as half of it
};
// The passable ones are as high as they can be, so they still rise above a shallow floor.
static const WallShape wall_shapes[] = {
    {trMark("button", "Wall: blocks"), seabed_ridge, 600.0f},
    {trMark("button", "Low: passable"), 0.82f, 600.0f},
    {trMark("button", "Hill: passable"), 0.82f, 3000.0f},
};

static glm::u8vec4 featureColor(float height)
{
    return height >= seabed_listener_height ? blocking_color : passable_color;
}

static void moveFeatures(std::vector<float>& features, glm::vec2 offset)
{
    for(size_t begin = 0, end = seabedFeatureEnd(features, 0); end != begin; begin = end, end = seabedFeatureEnd(features, begin))
    {
        for(size_t point = begin + 3; point < end; point += 2)
        {
            features[point] += offset.x;
            features[point + 1] += offset.y;
        }
    }
}

// Adds the points between first and last that a straight line would miss by more than tolerance, so that a drawn wall
// has few points to drag.
static void keepBends(const std::vector<glm::vec2>& points, size_t first, size_t last, float tolerance, std::vector<glm::vec2>& kept)
{
    const glm::vec2 line = points[last] - points[first];
    const float length_squared = glm::dot(line, line);
    size_t furthest = first;
    float most = tolerance;
    for(size_t index = first + 1; index < last; index++)
    {
        const glm::vec2 offset = points[index] - points[first];
        const float along = length_squared > 0.0f ? std::clamp(glm::dot(offset, line) / length_squared, 0.0f, 1.0f) : 0.0f;
        const float distance = glm::length(offset - line * along);
        if (distance > most)
        {
            most = distance;
            furthest = index;
        }
    }
    if (furthest == first)
        return;
    keepBends(points, first, furthest, tolerance, kept);
    kept.push_back(points[furthest]);
    keepBends(points, furthest, last, tolerance, kept);
}

// Where the same wall is in the seabed now, or features.size() when it is gone.
static size_t findWall(const std::vector<float>& features, const std::vector<float>& wall)
{
    for(size_t begin = 0, end = seabedFeatureEnd(features, 0); end != begin; begin = end, end = seabedFeatureEnd(features, begin))
    {
        if (end - begin == wall.size() && std::equal(wall.begin(), wall.end(), features.begin() + std::ptrdiff_t(begin)))
            return begin;
    }
    return features.size();
}

GuiMapEditor::GuiMapEditor(GuiRadarView* radar, std::function<void()> on_done)
: GuiElement(radar, "MAP_EDITOR"), radar(radar)
{
    setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);

    auto menu = new GuiElement(this, "MAP_EDITOR_MENU");
    menu->setPosition(20, 20, sp::Alignment::TopLeft)->setSize(250, GuiElement::GuiSizeMax)->setAttribute("layout", "vertical");
    auto addButton = [menu](const string& id, const string& text, std::function<void()> func) {
        auto button = new GuiButton(menu, id, text, func);
        button->setSize(GuiElement::GuiSizeMax, 50);
        return button;
    };
    const float group_gap = 25.0f;
    addButton("MAP_EDITOR_DONE", tr("button", "Done editing"), on_done);
    addTool(menu, Tool::Draw, tr("button", "Draw wall"))->setMargins(0, group_gap, 0, 0);
    addTool(menu, Tool::Line, tr("button", "Straight wall"));
    addTool(menu, Tool::Erase, tr("button", "Erase"));
    addTool(menu, Tool::Rocks, tr("button", "Scatter rocks"));
    addButton("MAP_EDITOR_UNDO", tr("button", "Undo"), []() {
        if (gameGlobalInfo->restoreSeabed() == 0)
            gameGlobalInfo->gm_messages.emplace_back(tr("gm", "Nothing to undo."));
    })->setMargins(0, group_gap, 0, 0);
    addButton("MAP_EDITOR_OPEN", tr("button", "Open picture"), [this]() { listPictures(); })->setMargins(0, group_gap, 0, 0);
    addButton("MAP_EDITOR_SAVE", tr("button", "Save picture"), [this]() { savePicture(); });
    addTool(menu, Tool::Select, tr("button", "Select / move"))->setMargins(0, group_gap, 0, 0);
    copy_button = addTool(menu, Tool::Copy, tr("button", "Copy wall"));
    delete_button = addButton("MAP_EDITOR_DELETE", tr("button", "Delete wall"), [this]() { deleteSelected(); });
    for(const WallShape& wall_shape : wall_shapes)
    {
        const size_t index = shape_buttons.size();
        auto button = new GuiToggleButton(menu, "MAP_EDITOR_SHAPE_" + string(int(index)), tr("button", wall_shape.name), [this, index](bool) { setShape(index); });
        button->setSize(GuiElement::GuiSizeMax, 50)->setMargins(0, index == 0 ? group_gap : 0.0f, 0, 0);
        shape_buttons.push_back(button);
    }
    setShape(0);

    hint = new GuiLabel(this, "MAP_EDITOR_HINT", "", 25);
    hint->addBackground()->setPosition(0, 20, sp::Alignment::TopCenter)->setSize(800, 50);

    picture_list = new GuiListbox(this, "MAP_EDITOR_PICTURES", [this](int index, string value) { openPicture(value); });
    picture_list->setPosition(290, 95, sp::Alignment::TopLeft)->setSize(350, 600);
    open();
}

GuiToggleButton* GuiMapEditor::addTool(GuiContainer* menu, Tool new_tool, const string& text)
{
    auto button = new GuiToggleButton(menu, "MAP_EDITOR_TOOL_" + string(int(new_tool)), text, [this, new_tool](bool) { setTool(new_tool); });
    button->setSize(GuiElement::GuiSizeMax, 50);
    tool_buttons.emplace_back(new_tool, button);
    return button;
}

void GuiMapEditor::setShape(size_t new_shape)
{
    shape = new_shape;
    for(size_t index = 0; index < shape_buttons.size(); index++)
        shape_buttons[index]->setValue(index == shape);
}

void GuiMapEditor::setTool(Tool new_tool)
{
    tool = new_tool;
    stroke.clear();
    picture_list->hide();
    if (tool != Tool::Select && tool != Tool::Copy)
        selected_wall.clear();
    if (tool == Tool::Rocks)
        makeRocks();
    for(GuiToggleButton* button : shape_buttons)
        button->setVisible(tool == Tool::Draw || tool == Tool::Line);
    for(auto& [button_tool, button] : tool_buttons)
        button->setValue(button_tool == tool);
    switch(tool)
    {
    case Tool::Select: hint->setText(tr("gm", "Click a wall to select it. Drag it, or one of its points, to move it")); break;
    case Tool::Copy: hint->setText(tr("gm", "Click where the copies go")); break;
    case Tool::Draw: hint->setText(tr("gm", "Hold the mouse button and draw")); break;
    case Tool::Line: hint->setText(tr("gm", "Drag from one end to the other")); break;
    case Tool::Erase: hint->setText(tr("gm", "Rub out walls. Zoom in for a finer eraser")); break;
    case Tool::Rocks: hint->setText(tr("gm", "Click to place these rocks. Orange ones block, blue ones are passable")); break;
    }
}

void GuiMapEditor::open()
{
    setTool(Tool::Draw);
}

void GuiMapEditor::onUpdate()
{
    if (!gameGlobalInfo || !isVisible())
        return;
    const std::vector<float>& features = gameGlobalInfo->seabed_features;
    if (!selected_wall.empty() && findWall(features, selected_wall) == features.size())
        selected_wall.clear();      // undone or replaced by a picture
    if (tool == Tool::Copy && selected_wall.empty())
        setTool(Tool::Select);
    copy_button->setVisible(!selected_wall.empty());
    delete_button->setVisible(!selected_wall.empty());
}

float GuiMapEditor::pixelsPerUnit() const
{
    return std::min(rect.size.x, rect.size.y) * 0.5f / radar->getDistance();
}

float GuiMapEditor::brushRadius() const
{
    return brush_pixels / pixelsPerUnit();
}

size_t GuiMapEditor::wallAt(glm::vec2 position) const
{
    return seabedWallAt(gameGlobalInfo->seabed_features, position, 10.0f / pixelsPerUnit());
}

void GuiMapEditor::drawWall(sp::RenderTarget& renderer, const std::vector<float>& features, size_t begin, glm::u8vec4 color, bool show_width) const
{
    std::vector<glm::vec2> line;
    const float radius = std::max(features[begin + 1] * seabed_wall_reach * pixelsPerUnit(), 2.5f);
    glm::vec2 ring{0.0f, 0.0f};
    const size_t end = seabedFeatureEnd(features, begin);
    for(size_t point = begin + 3; point < end; point += 2)
    {
        line.push_back(radar->worldToScreen(glm::vec2(features[point], features[point + 1])));
        // One wall can have hundreds of points: rings that overlap say nothing more.
        if (line.size() == 1 ? show_width || end == point + 2 : show_width && glm::distance(ring, line.back()) >= radius)
        {
            ring = line.back();
            renderer.drawCircleOutline(ring, radius, 2.0f, color);
        }
    }
    renderer.drawLine(line, color);
}

void GuiMapEditor::onDraw(sp::RenderTarget& renderer)
{
    if (!gameGlobalInfo)
        return;
    const bool erasing = tool == Tool::Erase && !stroke.empty();
    const std::vector<float>& features = erasing ? edited : gameGlobalInfo->seabed_features;
    for(size_t begin = 0, end = seabedFeatureEnd(features, 0); end != begin; begin = end, end = seabedFeatureEnd(features, begin))
    {
        if (features[begin] > seabed_channel)
        {
            // A rock, or a wall shorter than it is wide: its line alone would be too small to see.
            const bool is_short = end - begin <= 7 && glm::distance(glm::vec2(features[begin + 3], features[begin + 4]), glm::vec2(features[end - 2], features[end - 1])) < features[begin + 1];
            drawWall(renderer, features, begin, featureColor(features[begin]), is_short);
        }
    }
    if (!selected_wall.empty())
    {
        const std::vector<float> wall = movedWall();
        drawWall(renderer, wall, 0, marked_color, true);
        for(size_t point = 3; point + 1 < wall.size(); point += 2)
            renderer.drawCircleOutline(radar->worldToScreen(glm::vec2(wall[point], wall[point + 1])), handle_pixels, 3.0f, marked_color);
    }

    const glm::vec2 mouse = radar->screenToWorld(hover_coordinates);
    std::vector<float> preview;
    switch(tool)
    {
    case Tool::Select:
        if (size_t begin = wallAt(mouse); stroke.empty() && begin < features.size())
            drawWall(renderer, features, begin, marked_color, true);
        break;
    case Tool::Copy:
        if (!selected_wall.empty())
            preview = selectedWallAt(mouse);
        break;
    case Tool::Draw:
    case Tool::Line:
        seabedAddFeature(preview, wall_shapes[shape].height, wall_shapes[shape].width, stroke.empty() ? std::vector<glm::vec2>{mouse} : stroke);
        break;
    case Tool::Erase:
        for(glm::vec2 point : stroke)
            renderer.drawCircleOutline(radar->worldToScreen(point), brush_pixels, 1.0f, glm::u8vec4(erase_color.r, erase_color.g, erase_color.b, 90));
        renderer.drawCircleOutline(hover_coordinates, brush_pixels, 2.0f, erase_color);
        break;
    case Tool::Rocks:
        preview = rocksAt(mouse);
        break;
    }
    for(size_t begin = 0, end = seabedFeatureEnd(preview, 0); end != begin; begin = end, end = seabedFeatureEnd(preview, begin))
        drawWall(renderer, preview, begin, featureColor(preview[begin]), true);
}

bool GuiMapEditor::onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    if (button == sp::io::Pointer::Button::Right)
        return false;
    stroke = {radar->screenToWorld(position)};
    if (tool == Tool::Select)
        grabWall(stroke.front());
    if (tool == Tool::Erase)
    {
        edited = gameGlobalInfo->seabed_features;
        seabedErase(edited, stroke.front(), brushRadius());
    }
    return true;
}

void GuiMapEditor::onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id)
{
    if (stroke.empty())
        return;
    const glm::vec2 point = radar->screenToWorld(position);
    if (tool == Tool::Erase)
        eraseTo(point);
    else if (tool == Tool::Line || tool == Tool::Select)
        stroke = {stroke.front(), point};
    // Closer points than this add nothing to a wall this wide, and every point costs time in seabedHeight.
    else if (tool == Tool::Draw && glm::distance(stroke.back(), point) >= std::max(wall_shapes[shape].width * 0.5f, 8.0f / pixelsPerUnit()))
        stroke.push_back(point);
}

void GuiMapEditor::onMouseUp(glm::vec2 position, sp::io::Pointer::ID id)
{
    if (stroke.empty())
        return;
    const glm::vec2 point = radar->screenToWorld(position);
    std::vector<float>& features = gameGlobalInfo->seabed_features;
    switch(tool)
    {
    case Tool::Select:
        stroke = {stroke.front(), point};
        if (isMoving())
        {
            const std::vector<float> wall = movedWall();
            gameGlobalInfo->checkpointSeabed();
            std::copy(wall.begin(), wall.end(), features.begin() + std::ptrdiff_t(findWall(features, selected_wall)));
            selected_wall = wall;
        }
        break;
    case Tool::Copy:
        if (!selected_wall.empty())
        {
            std::vector<float> copy = selectedWallAt(point);
            gameGlobalInfo->checkpointSeabed();
            features.insert(features.end(), copy.begin(), copy.end());
        }
        break;
    case Tool::Draw:
    case Tool::Line:
        if (stroke.back() != point)
            stroke.push_back(point);
        {
            std::vector<glm::vec2> points{stroke.front()};
            keepBends(stroke, 0, stroke.size() - 1, std::max(wall_shapes[shape].width * 0.25f, 2.0f / pixelsPerUnit()), points);
            if (stroke.size() > 1)
                points.push_back(stroke.back());
            gameGlobalInfo->checkpointSeabed();
            seabedAddFeature(features, wall_shapes[shape].height, wall_shapes[shape].width, points);
        }
        break;
    case Tool::Erase:
        eraseTo(point);
        finishErasing();
        break;
    case Tool::Rocks:
        if (std::vector<float> placed = rocksAt(point); !placed.empty())
        {
            gameGlobalInfo->checkpointSeabed();
            features.insert(features.end(), placed.begin(), placed.end());
            makeRocks();
        }
        break;
    }
    stroke.clear();
}

void GuiMapEditor::grabWall(glm::vec2 position)
{
    grabbed_point = 0;
    float nearest = handle_pixels * 1.5f / pixelsPerUnit();
    for(size_t point = 3; point + 1 < selected_wall.size(); point += 2)
    {
        const float distance = glm::distance(position, glm::vec2(selected_wall[point], selected_wall[point + 1]));
        if (distance >= nearest)
            continue;
        nearest = distance;
        grabbed_point = point;
    }
    if (grabbed_point > 0)
        return;
    const std::vector<float>& features = gameGlobalInfo->seabed_features;
    const size_t begin = wallAt(position);
    selected_wall.clear();
    if (begin < features.size())
        selected_wall.assign(features.begin() + std::ptrdiff_t(begin), features.begin() + std::ptrdiff_t(seabedFeatureEnd(features, begin)));
}

// A click with a slightly shaky hand moves nothing.
bool GuiMapEditor::isMoving() const
{
    return tool == Tool::Select && !selected_wall.empty() && stroke.size() > 1 && glm::distance(stroke.front(), stroke.back()) * pixelsPerUnit() >= 5.0f;
}

std::vector<float> GuiMapEditor::movedWall() const
{
    std::vector<float> wall = selected_wall;
    if (!isMoving())
        return wall;
    const glm::vec2 offset = stroke.back() - stroke.front();
    if (grabbed_point == 0)
    {
        moveFeatures(wall, offset);
    }
    else
    {
        wall[grabbed_point] += offset.x;
        wall[grabbed_point + 1] += offset.y;
    }
    return wall;
}

void GuiMapEditor::deleteSelected()
{
    std::vector<float>& features = gameGlobalInfo->seabed_features;
    const size_t begin = findWall(features, selected_wall);
    if (begin == features.size())
        return;
    gameGlobalInfo->checkpointSeabed();
    auto wall = features.begin() + std::ptrdiff_t(begin);
    features.erase(wall, wall + std::ptrdiff_t(selected_wall.size()));
    selected_wall.clear();
}

std::vector<float> GuiMapEditor::selectedWallAt(glm::vec2 position) const
{
    glm::vec2 low(selected_wall[3], selected_wall[4]);
    glm::vec2 high = low;
    for(size_t point = 5; point + 1 < selected_wall.size(); point += 2)
    {
        low = glm::min(low, glm::vec2(selected_wall[point], selected_wall[point + 1]));
        high = glm::max(high, glm::vec2(selected_wall[point], selected_wall[point + 1]));
    }
    std::vector<float> wall = selected_wall;
    moveFeatures(wall, position - (low + high) * 0.5f);
    return wall;
}

void GuiMapEditor::eraseTo(glm::vec2 position)
{
    // In steps, so a fast mouse leaves no gaps.
    const float radius = brushRadius();
    const glm::vec2 start = stroke.back();
    const int steps = int(std::ceil(glm::distance(start, position) / (radius * 0.5f)));
    for(int step = 1; step <= steps; step++)
    {
        stroke.push_back(start + (position - start) * (float(step) / float(steps)));
        seabedErase(edited, stroke.back(), radius);
    }
}

// Rock that is no wall, such as a picture's, is dug away with a channel under the brush.
void GuiMapEditor::finishErasing()
{
    const float radius = brushRadius();
    auto isRock = [&](glm::vec2 position) {
        const float inside = radius * 0.7f;
        for(glm::vec2 offset : {glm::vec2(0.0f, 0.0f), glm::vec2(inside, 0.0f), glm::vec2(-inside, 0.0f), glm::vec2(0.0f, inside), glm::vec2(0.0f, -inside)})
            if (seabedHeight(gameGlobalInfo->seabed_seed, edited, position + offset, false) >= seabed_listener_height)
                return true;
        return false;
    };
    std::vector<float> channels;
    std::vector<glm::vec2> run;
    for(glm::vec2 point : stroke)
    {
        if (isRock(point))
        {
            run.push_back(point);
            continue;
        }
        if (!run.empty())
            seabedAddFeature(channels, seabed_channel, radius * 2.0f, run);
        run.clear();
    }
    if (!run.empty())
        seabedAddFeature(channels, seabed_channel, radius * 2.0f, run);
    edited.insert(edited.end(), channels.begin(), channels.end());

    if (edited == gameGlobalInfo->seabed_features)
        return;
    gameGlobalInfo->checkpointSeabed();
    gameGlobalInfo->seabed_features = edited;
}

void GuiMapEditor::makeRocks()
{
    rocks.clear();
    for(int count = 0; count < 20; count++)
    {
        const glm::vec2 spot = vec2FromAngle(random(0.0f, 360.0f)) * (rock_field_radius * std::sqrt(random(0.0f, 1.0f)));   // the root spreads them evenly
        const float width = random(300.0f, 1200.0f);
        // Cut off at 1; about half of them block.
        const float height = std::min(random(0.4f, 1.3f), 1.0f);
        // Two points, so it isn't perfectly round.
        seabedAddFeature(rocks, height, width, {spot, spot + glm::vec2(random(-width, width), random(-width, width)) * 0.5f});
    }
}

std::vector<float> GuiMapEditor::rocksAt(glm::vec2 position) const
{
    const float clearance = 800.0f;     // world units between a rock and a hull
    auto isClear = [](glm::vec2 spot, float radius) {
        foreach(SpaceObject, obj, space_object_list)
            if (P<SpaceShip>(obj) && glm::distance(obj->getPosition(), spot) < radius + obj->getRadius())
                return false;
        return true;
    };
    std::vector<float> moved = rocks;
    moveFeatures(moved, position);
    std::vector<float> clear;
    for(size_t begin = 0, end = seabedFeatureEnd(moved, 0); end != begin; begin = end, end = seabedFeatureEnd(moved, begin))
    {
        if (isClear(glm::vec2(moved[begin + 3], moved[begin + 4]), moved[begin + 1] * 2.0f + clearance))
            clear.insert(clear.end(), moved.begin() + std::ptrdiff_t(begin), moved.begin() + std::ptrdiff_t(end));
    }
    return clear;
}

void GuiMapEditor::listPictures()
{
    if (picture_list->isVisible())
    {
        picture_list->hide();
        return;
    }
    const std::vector<string> names = GameGlobalInfo::findSeabedImages();
    if (names.empty())
    {
        gameGlobalInfo->gm_messages.emplace_back(tr("gm", "No pictures found. Put PNG files in the game's resources/seabeds folder, or press \"Save picture\" to make one. Black is deep, white is rock."));
        return;
    }
    picture_list->setOptions(names);
    picture_list->setSelectionIndex(-1)->show();
}

// The picture is the whole seabed, so it replaces the walls and channels too.
void GuiMapEditor::openPicture(const string& name)
{
    picture_list->hide();
    gameGlobalInfo->checkpointSeabed();
    if (gameGlobalInfo->loadSeabedImage(name, seabed_map_reach * 2.0f))
    {
        gameGlobalInfo->seabed_features.clear();
        gameGlobalInfo->gm_messages.emplace_back(tr("gm", "Opened {name}. \"Undo\" brings the old seabed back.").format({{"name", name}}));
    }
    else
    {
        gameGlobalInfo->restoreSeabed();
        gameGlobalInfo->gm_messages.emplace_back(tr("gm", "Can't read {name}: is it a PNG picture?").format({{"name", name}}));
    }
}

void GuiMapEditor::savePicture()
{
    const string path = gameGlobalInfo->saveSeabedImage();
    if (path == "")
        gameGlobalInfo->gm_messages.emplace_back(tr("gm", "Can't write the picture. EmptyEpsilon.log says where it tried."));
    else
        gameGlobalInfo->gm_messages.emplace_back(tr("gm", "Saved the seabed as {path}. Edit it with any paint program (black is deep, white is rock), then press \"Open picture\".").format({{"path", path}}));
}
