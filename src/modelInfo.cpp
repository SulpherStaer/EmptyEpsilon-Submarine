#include <graphics/opengl.h>
#include <glm/gtc/type_ptr.hpp>

#include "engine.h"
#include "particleEffect.h"
#include "vectorUtils.h"
#include "textureManager.h"
#include "modelInfo.h"
#include "featureDefs.h"
#include "main.h"

#include "shaderRegistry.h"

ModelInfo::ModelInfo()
: last_engine_particle_time(0), engine_scale(0)
{
}

void ModelInfo::setData(string name)
{
    this->data = ModelData::getModel(name);
    if (!this->data)
    {
        LOG(WARNING) << "Failed to find model data for: " << name;
    }
}

void ModelInfo::render(glm::vec2 position, float rotation, const glm::mat4& model_matrix)
{
    if (!data)
        return;

    data->render(model_matrix);

    if (engine_scale > 0.0f)
    {
        if (engine->getElapsedTime() - last_engine_particle_time > 0.1f)
        {
            for (unsigned int n=0; n<data->engine_emitters.size(); n++)
            {
                glm::vec3 offset = data->engine_emitters[n].position * data->scale;
                glm::vec2 pos2d = position + rotateVec2(glm::vec2(offset.x, offset.y), rotation);
                glm::vec3 color = data->engine_emitters[n].color;
                glm::vec3 pos3d = glm::vec3(pos2d.x, pos2d.y, offset.z);
                float scale = data->scale * data->engine_emitters[n].scale * engine_scale;
                ParticleEngine::spawn(pos3d, pos3d, color, color, scale, 0.0, 5.0);
            }
            last_engine_particle_time = engine->getElapsedTime();
        }
    }
}

