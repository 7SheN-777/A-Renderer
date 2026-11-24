#include "PhysicsWorld.h"
#include <algorithm>
#include <utility>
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
    PhysicsAccumulator = 0.0f;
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

void PhysicsWorld::Update(float DeltaTime)
{
    // 限制单帧时间，避免窗口卡顿后积累过多模拟任务
    DeltaTime = std::min(DeltaTime, 0.1f);

    PhysicsAccumulator += DeltaTime;

    while (PhysicsAccumulator >= FixedDeltaTime)
    {
        Step(FixedDeltaTime);

        PhysicsAccumulator -= FixedDeltaTime;
    }
}

void PhysicsWorld::Step(float DeltaTime)
{
    for (auto& Particle : Particles)
    {
        if (Particle->bIsStatic)
        {
            continue;
        }

        // 保存物理更新前的位置
        Particle->previousPosition = Particle->position;

        // 半隐式欧拉积分
        Particle->acceleration = Gravity;

        Particle->velocity += Particle->acceleration * DeltaTime;

        Particle->position += Particle->velocity * DeltaTime;

        Log("x:", Particle->position.x, " y:", Particle->position.y);
    }
}