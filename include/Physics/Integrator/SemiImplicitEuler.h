// SemiImplicitEuler 先用加速度更新速度，再用新速度推进粒子位置。

#pragma once

#include "Integrator.h"

class SemiImplicitEuler : public Integrator
{
public:
    void Integrate(
        PhysicsState& State,
        float DeltaTime,
        const ForceFunction& CalculateForce) override
    {
        CalculateForce(State);

        for (ParticleState& P : State.Particles)
        {
            if (P.Particle->bIsStatic)
                continue;

            P.velocity += P.acceleration * DeltaTime;

            P.position += P.velocity * DeltaTime;
        }
    }
};