#pragma once

#include "Particle.h"

class Integrator
{
public:
    virtual ~Integrator() = default;

    virtual void Integrate(
        Particle2D& Particle,
        float DeltaTime) = 0;
};