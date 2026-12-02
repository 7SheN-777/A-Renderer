// ParticleState 保存单个粒子的积分状态；SpringState 保存弹簧端点及参数。
// PhysicsState 将粒子与弹簧状态汇集成一次积分所需的场景快照。


#pragma once

#include "Particle.h"
#include <vector>

// 单个粒子在某一时刻的数值状态
struct ParticleState
{
    Particle2D* Particle = nullptr;

    Vec2f position{ 0.0f, 0.0f };
    Vec2f velocity{ 0.0f, 0.0f };
    Vec2f acceleration{ 0.0f, 0.0f };
    Vec2f force{ 0.0f, 0.0f };
};

// 弹簧的数值状态
struct SpringState
{
    Particle2D* ParticleA = nullptr;
    Particle2D* ParticleB = nullptr;

    float RestLength = 0.0f;
    float Stiffness = 0.0f;
    float Damping = 0.0f;
};

// 整个物理系统在某一时刻的状态
struct PhysicsState
{
    std::vector<ParticleState> Particles;
    std::vector<SpringState> Springs;
};
