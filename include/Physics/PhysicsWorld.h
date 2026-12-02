// PhysicsWorld 管理二维粒子和弹簧，按固定步长调用积分器，并处理粒子间及窗口边界的碰撞。
// ParticleContact 记录一对接触粒子、接触法线和穿透深度，供位置与速度修正使用。

#pragma once

#include "Particle.h"
#include "Spring.h"
#include "Integrator/SemiImplicitEuler.h"
#include "Integrator/ParticleState.h"

#include <vector>
#include <memory>
#include <utility>

struct ParticleContact
{
    Particle2D* ParticleA = nullptr;
    Particle2D* ParticleB = nullptr;

    Vec2f Normal{ 0.0f, 0.0f };

    float Penetration = 0.0f;
};

class PhysicsWorld
{
public:
    PhysicsWorld();

    Particle2D* AddParticle(
        float Radius,
        float Mass,
        Vec2f Position,
        Vec2f Velocity = Vec2f{ 0.0f, 0.0f },
        bool IsStatic = false
    );

    Spring* AddSpring(
        Particle2D* A,
        Particle2D* B,
        float Stiffness,
        float Damping = 0.0f
    );

    void RemoveParticle(Particle2D* Particle);
    void Clear();

    size_t GetParticleCount() const;
    const Particle2D* GetParticle(size_t Index) const;

    size_t GetSpringCount() const;
    const Spring* GetSpring(size_t Index) const;

    // 更新物理世界，使用固定时间步长
    void Update(float DeltaTime);

    // 单次物理模拟
    void Step(float DeltaTime);

    void SetGravity(Vec2f NewGravity);

    // 获取当前渲染插值比例
    float GetInterpolationAlpha() const
    {
        return PhysicsAccumulator / FixedDeltaTime;
    }

	// 设置物理边界
    void SetBounds(const Rect2f& NewBounds);
    void SetRestitution(float Value);
    void SolveBoundaryCollisions();

    bool DetectCollision(Particle2D* A, Particle2D* B, ParticleContact& Contact);

	// 动态设置积分器
    void SetIntegrator(std::unique_ptr<Integrator> NewIntegrator);

private:
    void ResolveCollisionPosition(const ParticleContact& Contact);
    void ResolveCollisionVelocity(const ParticleContact& Contact);

	// 计算作用在粒子上的总力，包括重力和弹簧力
    Vec2f CalculateForce(const Particle2D& Particle) const;

    std::vector<std::unique_ptr<Particle2D>> Particles;
    std::vector<std::unique_ptr<Spring>> Springs;

    Vec2f Gravity = Vec2f{ 0.0f, -980.0f };

    // 固定物理步长：60Hz
    static constexpr float FixedDeltaTime = 1.0f / 60.0f;

    // 尚未执行物理模拟的累计时间
    float PhysicsAccumulator = 0.0f;

	// 物理边界
	float Restitution = 0.8f;// 恢复系数
    Rect2f Bounds{};

	// 碰撞迭代次数，越高越精确，但性能开销也越大
    int CollisionIterations = 8;

	// 积分器
    std::unique_ptr<Integrator> IntegratorMethod;

	// 保存当前物理世界的状态
    PhysicsState CaptureState() const;
    void ApplyState(const PhysicsState& State);

	// 计算作用在粒子上的总力，包括重力和弹簧力
    void CalculateForces(PhysicsState& State) const;
};