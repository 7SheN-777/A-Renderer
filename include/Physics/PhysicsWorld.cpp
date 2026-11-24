#include <algorithm>
#include <utility>
#include "PhysicsWorld.h"
#include "Logger.h"

Particle2D* PhysicsWorld::AddParticle(
    float Radius,
    float Mass,
    Vec2f Position,
    Vec2f Velocity,
    bool IsStatic)
{
    auto Particle = std::make_unique<Particle2D>(
        Radius,
        Mass,
        Position,
        Velocity,
        Vec2f{ 0.0f, 0.0f },
        IsStatic
    );

    Particle2D* ParticlePtr = Particle.get();

    Particles.push_back(std::move(Particle));

    return ParticlePtr;
}

void PhysicsWorld::RemoveParticle(Particle2D* Particle)
{
    auto It = std::find_if(
        Particles.begin(),
        Particles.end(),
        [Particle](const std::unique_ptr<Particle2D>& P)
        {
            return P.get() == Particle;
        }
    );

    if (It != Particles.end())
    {
        Particles.erase(It);
    }
}

void PhysicsWorld::Clear()
{
    Particles.clear();
}

size_t PhysicsWorld::GetParticleCount() const
{
    return Particles.size();
}

const Particle2D* PhysicsWorld::GetParticle(size_t Index) const
{
    if (Index >= Particles.size())
    {
        return nullptr;
    }

    return Particles[Index].get();
}

void PhysicsWorld::SetGravity(Vec2f NewGravity)
{
    Gravity = NewGravity;
}

void PhysicsWorld::Step(float DeltaTime)
{
    for (auto& Particle : Particles)
    {
        if (Particle->bIsStatic)
        {
            continue;
        }

        // Apply gravity
        Particle->acceleration = Gravity;

        // Semi-implicit Euler integration
        Particle->velocity += Particle->acceleration * DeltaTime;
        Particle->position += Particle->velocity * DeltaTime;

        Log(
            "Position: ",
            Particle->position.x,
            ", ",
            Particle->position.y
        );
    }
}
