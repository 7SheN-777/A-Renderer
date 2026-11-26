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