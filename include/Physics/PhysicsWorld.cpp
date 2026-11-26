#include "PhysicsWorld.h"
#include <cmath>
#include <algorithm>
#include <utility>
#include "Logger.h"
#include "Integrator/BackwardEuler.h"

PhysicsWorld::PhysicsWorld()
{
    IntegratorMethod = std::make_unique<BackwardEuler>();
}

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
    DeltaTime = Min(DeltaTime, 0.1f);

    PhysicsAccumulator += DeltaTime;

    while (PhysicsAccumulator >= FixedDeltaTime)
    {
        Step(FixedDeltaTime);

        PhysicsAccumulator -= FixedDeltaTime;
    }
}

void PhysicsWorld::Step(float DeltaTime)
{
    // 1. 保存当前物理状态
    PhysicsState State = CaptureState();

    // 2. 记录上一物理帧的位置，用于渲染插值
    for (auto& Particle : Particles)
    {
        Particle->previousPosition = Particle->position;
    }

    // 3. 创建力计算回调
    ForceFunction ForceCalculator =
        [this](PhysicsState& InState)
        {
            CalculateForces(InState);
        };

    // 4. 使用积分器更新整组粒子
    IntegratorMethod->Integrate(
        State,
        DeltaTime,
        ForceCalculator
    );

    // 5. 将计算结果写回真实粒子
    ApplyState(State);

    for (int Iteration = 0; Iteration < CollisionIterations; ++Iteration)
    {
        for (size_t i = 0; i < Particles.size(); ++i)
        {
            for (size_t j = i + 1; j < Particles.size(); ++j)
            {
                Particle2D* A = Particles[i].get();
                Particle2D* B = Particles[j].get();

                if (A->bIsStatic && B->bIsStatic)
                    continue;

                ParticleContact Contact;

                if (DetectCollision(A, B, Contact))
                {
                    ResolveCollisionPosition(Contact);
                    ResolveCollisionVelocity(Contact);
                }
            }
        }
    }

    // 5. 处理粒子与窗口边界的碰撞
    SolveBoundaryCollisions();
}

void PhysicsWorld::SetBounds(const Rect2f& NewBounds)
{
    Bounds = NewBounds;
}

void PhysicsWorld::SetRestitution(float Value)
{
	Restitution = std::clamp(Value, 0.0f, 1.0f);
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

bool PhysicsWorld::DetectCollision(
    Particle2D* A,
    Particle2D* B,
    ParticleContact& Contact)
{
    const Vec2f Delta = B->position - A->position;
    const float DistanceSquared = Dot(Delta, Delta);

    const float RadiusSum = A->radius + B->radius;

    if (DistanceSquared >= RadiusSum * RadiusSum)
        return false;

    const float Distance = std::sqrt(DistanceSquared);

    Contact.ParticleA = A;
    Contact.ParticleB = B;

    if (DistanceSquared <= 1e-12f)
    {
        // 两个圆心重合，无法通过位置差计算法线
        Contact.Normal = Vec2f{ 1.0f, 0.0f };
        Contact.Penetration = RadiusSum;
    }
    else
    {
        const float Distance = std::sqrt(DistanceSquared);

        Contact.Normal = Delta / Distance;
        Contact.Penetration = RadiusSum - Distance;
    }

    return true;
}

void PhysicsWorld::SetIntegrator(std::unique_ptr<Integrator> NewIntegrator)
{
    if (NewIntegrator)
    {
        IntegratorMethod = std::move(NewIntegrator);
    }
}

void PhysicsWorld::ResolveCollisionPosition(const ParticleContact& Contact)
{
    Particle2D* A = Contact.ParticleA;
    Particle2D* B = Contact.ParticleB;

    const float InvMassA = A->bIsStatic ? 0.0f : 1.0f / A->mass;
    const float InvMassB = B->bIsStatic ? 0.0f : 1.0f / B->mass;

    const float InvMassSum = InvMassA + InvMassB;

    if (InvMassSum <= 0.0f)
        return;

    // 将穿透距离按照质量比例分配给两个粒子
    const Vec2f Correction =
        Contact.Normal * (Contact.Penetration / InvMassSum);

    A->position -= Correction * InvMassA;
    B->position += Correction * InvMassB;
}

void PhysicsWorld::ResolveCollisionVelocity(const ParticleContact& Contact)
{
    Particle2D* A = Contact.ParticleA;
    Particle2D* B = Contact.ParticleB;

    const float InvMassA = A->bIsStatic ? 0.0f : 1.0f / A->mass;
    const float InvMassB = B->bIsStatic ? 0.0f : 1.0f / B->mass;

    const float InvMassSum = InvMassA + InvMassB;

    if (InvMassSum <= 0.0f)
        return;

    // 计算相对速度
    const Vec2f RelativeVelocity = B->velocity - A->velocity;

    // 相对速度在碰撞法线方向上的分量
    const float NormalVelocity = Dot(RelativeVelocity, Contact.Normal);

    // 如果两个粒子正在分离，则不需要施加冲量
    if (NormalVelocity >= 0.0f)
        return;

    // 恢复系数取两个粒子中较小的值
    const float E = Restitution;

    // 计算冲量大小
    const float J = -(1.0f + E) * NormalVelocity / InvMassSum;

    const Vec2f Impulse = Contact.Normal * J;

    // 更新两个粒子的速度
    A->velocity -= Impulse * InvMassA;
    B->velocity += Impulse * InvMassB;
}


PhysicsState PhysicsWorld::CaptureState() const
{
    PhysicsState State;

    State.Particles.reserve(Particles.size());
    State.Springs.reserve(Springs.size());

    for (const auto& Particle : Particles)
    {
        ParticleState ParticleData;

        ParticleData.Particle = Particle.get();
        ParticleData.position = Particle->position;
        ParticleData.velocity = Particle->velocity;
        ParticleData.acceleration = Particle->acceleration;
        ParticleData.force = Particle->force;

        State.Particles.push_back(ParticleData);
    }

    for (const auto& Spring : Springs)
    {
        SpringState SpringData;

        SpringData.ParticleA = Spring->ParticleA;
        SpringData.ParticleB = Spring->ParticleB;
        SpringData.RestLength = Spring->RestLength;
        SpringData.Stiffness = Spring->Stiffness;
        SpringData.Damping = Spring->Damping;

        State.Springs.push_back(SpringData);
    }

    return State;
}


void PhysicsWorld::ApplyState(const PhysicsState& State)
{
    for (const ParticleState& ParticleData : State.Particles)
    {
        Particle2D* Particle = ParticleData.Particle;

        if (!Particle)
            continue;

        Particle->position = ParticleData.position;
        Particle->velocity = ParticleData.velocity;
        Particle->acceleration = ParticleData.acceleration;
        Particle->force = ParticleData.force;
    }
}

void PhysicsWorld::CalculateForces(PhysicsState& State) const
{
    // 1. 清空所有粒子的力
    for (ParticleState& P : State.Particles)
    {
        P.force = Vec2f{ 0.0f, 0.0f };
    }

    // 2. 计算弹簧力
    for (const auto& Spring : Springs)
    {
        Particle2D* A = Spring->ParticleA;
        Particle2D* B = Spring->ParticleB;

        if (!A || !B)
            continue;

        const Vec2f SpringForce = Spring->CalculateSpringForce(State);

        // 找到对应的状态并施加作用力
        for (ParticleState& P : State.Particles)
        {
            if (P.Particle == A)
                P.force += SpringForce;

            if (P.Particle == B)
                P.force -= SpringForce;
        }
    }

    // 3. 计算重力和加速度
    for (ParticleState& P : State.Particles)
    {
        if (P.Particle->bIsStatic)
            continue;

        P.force += Gravity * P.Particle->mass;

        P.acceleration = P.force / P.Particle->mass;
    }
}
