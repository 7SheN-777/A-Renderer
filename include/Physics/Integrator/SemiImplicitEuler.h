#pragma once

#include "Integrator.h"

class SemiImplicitEuler : public Integrator
{
public:
    void Integrate(Particle2D& Particle, float DeltaTime) override
    {
        Particle.acceleration = Particle.force / Particle.mass;

        Particle.velocity += Particle.acceleration * DeltaTime;
        Particle.position += Particle.velocity * DeltaTime;
    }
};