#pragma once

#include "Particle.h"
#include <vector>

// 单个粒子在某一时刻的数值状态
struct ParticleState
{
    // 对应的真实粒子，用于读取质量、半径等属性
    Particle2D* Particle = nullptr;

    Vec2f position{ 0.0f, 0.0f };
    Vec2f velocity{ 0.0f, 0.0f };
    Vec2f acceleration{ 0.0f, 0.0f };
    Vec2f force{ 0.0f, 0.0f };
};

// 整个物理系统在某一时刻的状态
struct PhysicsState
{
    std::vector<ParticleState> Particles;
};