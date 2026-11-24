#pragma once
#include "Particle.h"

class Spring
{
public:
    Particle2D* ParticleA = nullptr;
    Particle2D* ParticleB = nullptr;

    float RestLength = 0.0f;
    float Stiffness = 100.0f;
    float Damping = 0.0f;

    Spring(
        Particle2D* A,
        Particle2D* B,
        float InStiffness,
        float InDamping = 0.0f
    );

    Vec2f CalculateSpringForce() const;
};

inline Spring::Spring(
    Particle2D* A,
    Particle2D* B,
    float InStiffness,
    float InDamping
)
    : ParticleA(A),
    ParticleB(B),
    Stiffness(InStiffness),
    Damping(InDamping)
{
    if (ParticleA == nullptr || ParticleB == nullptr)
    {
        return;
    }

    const Vec2f Delta = ParticleB->position - ParticleA->position;
    RestLength = Length(Delta);
}

inline Vec2f Spring::CalculateSpringForce() const
{
    if (ParticleA == nullptr || ParticleB == nullptr)
    {
        return Vec2f{ 0.0f, 0.0f };
    }

    const Vec2f Delta =
        ParticleB->position - ParticleA->position;

    const float CurrentLength = Length(Delta);

    if (CurrentLength <= 1e-6f)
    {
        return Vec2f{ 0.0f, 0.0f };
    }

    // 弹簧方向
    const Vec2f Direction = Delta / CurrentLength;

    // 弹性力
    const float Extension = CurrentLength - RestLength;

    const Vec2f SpringForce =
        Direction * (Stiffness * Extension);

    // 两个粒子的相对速度
    const Vec2f RelativeVelocity =
        ParticleB->velocity - ParticleA->velocity;

    // 相对速度在弹簧方向上的投影
    const float RelativeSpeed =
        Dot(RelativeVelocity, Direction);

    // 阻尼力
    const Vec2f DampingForce =
        Direction * (Damping * RelativeSpeed);

    return SpringForce + DampingForce;
}