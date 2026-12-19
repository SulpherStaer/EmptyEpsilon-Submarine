#ifndef MODEL_INFO_H
#define MODEL_INFO_H

#include "modelData.h"

class ModelInfo : sp::NonCopyable
{
private:
    P<ModelData> data;
    float last_engine_particle_time;
public:
    ModelInfo();

    float engine_scale;

    void render(glm::vec2 position, float rotation, const glm::mat4& model_matrix);

    void setData(P<ModelData> data) { this->data = data; }
    void setData(string name);
};

#endif//MODEL_INFO_H
