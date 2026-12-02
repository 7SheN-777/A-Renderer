// Spring 连接两个粒子，保存原长、刚度与阻尼，并计算弹簧力及二维刚度矩阵分量。

#pragma once
#include "Particle.h"
#include "Integrator/ParticleState.h"

#include <cmath>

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

    Vec2f CalculateSpringForce(const PhysicsState& State) const;

    void CalculateStiffnessMatrix(
        const PhysicsState& State,
        float& Kxx,
        float& Kxy,
        float& Kyy) const;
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

inline Vec2f Spring::CalculateSpringForce(
    const PhysicsState& State) const
{
    if (!ParticleA || !ParticleB)
        return Vec2f{ 0.0f, 0.0f };

    const ParticleState* StateA = nullptr;
    const ParticleState* StateB = nullptr;

    for (const ParticleState& P : State.Particles)
    {
        if (P.Particle == ParticleA)
            StateA = &P;

        if (P.Particle == ParticleB)
            StateB = &P;
    }

    if (!StateA || !StateB)
        return Vec2f{ 0.0f, 0.0f };

    const Vec2f Delta = StateB->position - StateA->position;

    const float CurrentLength = Length(Delta);

    if (CurrentLength <= 1e-6f)
        return Vec2f{ 0.0f, 0.0f };

    const Vec2f Direction = Delta / CurrentLength;

    const float Extension = CurrentLength - RestLength;

    const Vec2f SpringForce =
        Direction * (Stiffness * Extension);

    const Vec2f RelativeVelocity =
        StateB->velocity - StateA->velocity;

    const float RelativeSpeed =
        Dot(RelativeVelocity, Direction);

    const Vec2f DampingForce =
        Direction * (Damping * RelativeSpeed);

    return SpringForce + DampingForce;
}

inline void Spring::CalculateStiffnessMatrix(
    const PhysicsState& State,
    float& Kxx,
    float& Kxy,
    float& Kyy) const
{
    const ParticleState* A = nullptr;
    const ParticleState* B = nullptr;

    for (const ParticleState& P : State.Particles)
    {
        if (P.Particle == ParticleA)
            A = &P;

        if (P.Particle == ParticleB)
            B = &P;
    }

    if (!A || !B)
        return;

    const Vec2f Delta = B->position - A->position;
    const float Length = std::sqrt(
        Delta.x * Delta.x + Delta.y * Delta.y
    );

    if (Length < 1e-6f)
        return;

    const Vec2f Direction = Delta / Length;

    const float Ratio = RestLength / Length;

    Kxx = Stiffness * (1.0f - Ratio * Direction.y * Direction.y);
    Kxy = Stiffness * Ratio * Direction.x * Direction.y;
    Kyy = Stiffness * (1.0f - Ratio * Direction.x * Direction.x);
}