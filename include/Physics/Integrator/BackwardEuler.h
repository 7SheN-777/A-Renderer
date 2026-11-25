#pragma once
#include "Integrator/Integrator.h"

class BackwardEuler : public Integrator
{
public:
	void Integrate(Particle2D& Particle, float DeltaTime) override
	{
		Particle.acceleration = Particle.force / Particle.mass;

		Vec2f NewVelocity = Particle.velocity + Particle.acceleration * DeltaTime;

		Vec2f NewPosition = Particle.position + NewVelocity * DeltaTime;
		Particle.velocity = NewVelocity;
		Particle.position = NewPosition;
	}
};