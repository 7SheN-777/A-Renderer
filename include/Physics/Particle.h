#pragma once
#include "CoreMath.h"

class Particle2D
{
public:
	int radius;
	float mass;
	Vec2f position;
	Vec2f velocity;
	Vec2f acceleration;

	Particle2D(int Radius, float Mass, Vec2f Position, Vec2f Velocity, Vec2f Acceleration)
		: radius(Radius), mass(Mass), position(Position), velocity(Velocity), acceleration(Acceleration)
	{}

	void Update(float deltaTime)
	{
		// Update velocity based on acceleration
		velocity.x += acceleration.x * deltaTime;
		velocity.y += acceleration.y * deltaTime;
		// Update position based on velocity
		position.x += velocity.x * deltaTime;
		position.y += velocity.y * deltaTime;
	}
};