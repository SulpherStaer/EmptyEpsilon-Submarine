#ifndef MODEL_DATA_H
#define MODEL_DATA_H

#include "graphics/texture.h"

#include "mesh.h"
#include "shaderRegistry.h"

#include <unordered_map>
#include <glm/vec3.hpp>

class SpaceObject;

class EngineEmitterData
{
public:
    glm::vec3 position{};
    glm::vec3 color{};
    float scale;

    EngineEmitterData(glm::vec3 position, glm::vec3 color, float scale) : position(position), color(color), scale(scale) {}
};

class ModelData : public PObject
{
private:
    static std::unordered_map<string, P<ModelData> > data_map;
public:
    static P<ModelData> getModel(string name);
    static std::vector<string> getModelDataNames();

private:
    string name;
    string mesh_name;
    string texture_name;
    string specular_texture_name;
    string illumination_texture_name;

    bool loaded;

    Mesh* mesh;
    glm::vec3 mesh_offset{};
    sp::Texture* texture;
    sp::Texture* specular_texture;
    sp::Texture* illumination_texture;
    ShaderRegistry::Shaders shader_id;
    float scale;

    float radius;

    /*!
     * \brief 2D colission box of the ship.
     * As the game is only 2D, we only need a width & height that indicates the collission object.
     */
    glm::vec2 collision_box{0, 0};

    std::vector<glm::vec3> tube_position;
    std::vector<EngineEmitterData> engine_emitters;

public:
    ModelData();

    void setName(string name);
    string getName();
    void setMesh(string mesh_name);

    void setTexture(string texture_name);

    void setSpecular(string specular_texture_name);

    void setIllumination(string illumination_texture_name);

    // Compensates for a model with its origin in the wrong place.
    void setRenderOffset(glm::vec3 mesh_offset);

    void setScale(float scale);
    void setRadius(float radius);
    void setCollisionBox(glm::vec2 collision_box);

    void addTubePosition(glm::vec3 position);

    void addEngineEmitter(glm::vec3 position, glm::vec3 color, float scale);
    //Deprecated: use addEngineEmitter
    void addEngineEmitor(glm::vec3 position, glm::vec3 color, float scale);

    glm::vec2 getTubePosition2D(int index);
    void setCollisionData(P<SpaceObject> object);
    float getRadius();

    void load();
    void render(const glm::mat4& model_matrix);

    friend class ModelInfo;
    friend class GuiRotatingModelView;
};

#endif//MODEL_DATA_H
