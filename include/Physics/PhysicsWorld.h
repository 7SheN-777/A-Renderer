#pragma once

#include "Particle.h"

#include <vector>
#include <memory>

class PhysicsWorld
{
public:

    // Particle management
    Particle2D* AddParticle(
        float Radius,
        float Mass,
        Vec2f Position,
        Vec2f Velocity = Vec2f{ 0.0f, 0.0f },
        bool IsStatic = false
    );

    void RemoveParticle(Particle2D* Particle);

    void Clear();

    // Particle access
    size_t GetParticleCount() const;

    const Particle2D* GetParticle(size_t Index) const;
    
    void Step(float DeltaTime);

    void SetGravity(Vec2f Gravity);

private:

    std::vector<std::unique_ptr<Particle2D>> Particles;

private:
    Vec2f Gravity = Vec2f{ 0.0f, -980.0f };
};
