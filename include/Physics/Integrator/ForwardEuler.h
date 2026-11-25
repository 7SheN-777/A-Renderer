#pragma once

#include "Integrator.h"

class ForwardEuler : public Integrator
{
public:
    void Integrate(Particle2D& Particle, float DeltaTime) override
    {
        Particle.acceleration = Particle.force / Particle.mass;

        // 使用当前速度更新位置
        Particle.position += Particle.velocity * DeltaTime;

        // 使用当前加速度更新速度
        Particle.velocity += Particle.acceleration * DeltaTime;
    }
};