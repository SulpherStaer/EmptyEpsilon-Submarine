#ifndef EXPLOSION_EFFECT_H
#define EXPLOSION_EFFECT_H

#include "spaceObject.h"
#include "glObjects.h"
#include "passiveSonar.h"

class ExplosionEffect : public SpaceObject, public Updatable
{
    constexpr static float maxLifetime = 2.f;
    constexpr static float ring_time = 4.0f;    // seconds it is still heard after it has burnt out, so Sonar's listen_interval can't miss it
    constexpr static int particleCount = 1000;

    float lifetime;
    float size;
    glm::vec3 particleDirections[particleCount];
    bool on_radar;
    static constexpr size_t max_quad_count = particleCount * 4;
    gl::Buffers<2> particlesBuffers{ gl::Unitialized{} };
public:
    ExplosionEffect();
    virtual ~ExplosionEffect();

    virtual void draw3DTransparent() override;
    virtual void drawOnRadar(sp::RenderTarget& renderer, glm::vec2 position, float scale, float rotation, bool longRange) override;
    virtual void update(float delta) override;

    virtual float getBangRange() override { return passive_loud_bang; }

    void setSize(float size) { this->size = size; }
    void setOnRadar(bool on_radar) { this->on_radar = on_radar; }
private:
    void initializeParticles();
};

#endif//EXPLOSION_EFFECT_H
