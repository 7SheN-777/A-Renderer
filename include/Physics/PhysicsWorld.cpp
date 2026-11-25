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

Spring* PhysicsWorld::AddSpring(
    Particle2D* A,
    Particle2D* B,
    float Stiffness,
    float Damping
)
{
    if (A == nullptr || B == nullptr || A == B)
    {
        return nullptr;
    }

    auto NewSpring = std::make_unique<Spring>(
        A,
        B,
        Stiffness,
        Damping
    );

    Spring* SpringPtr = NewSpring.get();

    Springs.push_back(std::move(NewSpring));

    return SpringPtr;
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
    Springs.clear();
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

size_t PhysicsWorld::GetSpringCount() const
{
    return Springs.size();
}

const Spring* PhysicsWorld::GetSpring(size_t Index) const
{
    if (Index >= Springs.size())
    {
        return nullptr;
    }

    return Springs[Index].get();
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
    // 1. 清空所有粒子的力
    for (auto& Particle : Particles)
    {
        Particle->force = Vec2f{ 0.0f, 0.0f };
    }

    // 2. 计算弹簧力
    for (const auto& Spring : Springs)
    {
        Particle2D* A = Spring->ParticleA;
        Particle2D* B = Spring->ParticleB;

        if (!A || !B)
        {
            continue;
        }

        const Vec2f SpringForce = Spring->CalculateSpringForce();

        A->force += SpringForce;
        B->force -= SpringForce;
    }

    // 3. 更新粒子
    for (auto& Particle : Particles)
    {
        if (Particle->bIsStatic)
        {
            continue;
        }

        Particle->previousPosition = Particle->position;

        // 重力作为力加入
        Particle->force += Gravity * Particle->mass;

        // 根据牛顿第二定律计算加速度
        Particle->acceleration = Particle->force / Particle->mass;

        // 半隐式欧拉
        Particle->velocity += Particle->acceleration * DeltaTime;
        Particle->position += Particle->velocity * DeltaTime;
    }

    SolveBoundaryCollisions();
}

void PhysicsWorld::SetBounds(const Rect2f& NewBounds)
{
    Bounds = NewBounds;
}

void PhysicsWorld::SolveBoundaryCollisions()
{
    for (auto& Particle : Particles)
    {
        if (Particle->bIsStatic)
        {
            continue;
        }

        const float MinX = Bounds.MinX + Particle->radius;
        const float MaxX = Bounds.MaxX - Particle->radius;

        // 左边界
        if (Particle->position.x < MinX)
        {
            Particle->position.x = MinX;

            if (Particle->velocity.x < 0.0f)
            {
                Particle->velocity.x =
                    -Particle->velocity.x * Restitution;
            }
        }

        // 右边界
        if (Particle->position.x > MaxX)
        {
            Particle->position.x = MaxX;

            if (Particle->velocity.x > 0.0f)
            {
                Particle->velocity.x =
                    -Particle->velocity.x * Restitution;
            }
        }

        const float MinY = Bounds.MinY + Particle->radius;
        const float MaxY = Bounds.MaxY - Particle->radius;

        // 下边界
        if (Particle->position.y < MinY)
        {
            Particle->position.y = MinY;

            if (Particle->velocity.y < 0.0f)
                Particle->velocity.y = -Particle->velocity.y * Restitution;
        }

        // 上边界
        if (Particle->position.y > MaxY)
        {
            Particle->position.y = MaxY;

            if (Particle->velocity.y > 0.0f)
                Particle->velocity.y = -Particle->velocity.y * Restitution;
        }
    }
}