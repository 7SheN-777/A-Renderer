// ForwardEuler 用步进前的速度更新位置，再用该步的加速度更新速度。

#pragma once

#include "Integrator.h"

class ForwardEuler : public Integrator
{
public:
    void Integrate(
        PhysicsState& State,
        float DeltaTime,
        const ForceFunction& CalculateForce) override
    {
        // 先根据当前状态计算力
        CalculateForce(State);

        for (ParticleState& P : State.Particles)
        {
            if (P.Particle->bIsStatic)
                continue;

            // 前向欧拉：使用旧速度更新位置
            P.position += P.velocity * DeltaTime;

            // 使用旧加速度更新速度
            P.velocity += P.acceleration * DeltaTime;
        }
    }
};