#pragma once

#include "ParticleState.h"
#include <functional>

// 接收整个物理状态，计算并更新其中的力与加速度
using ForceFunction = std::function<void(PhysicsState&)>;

class Integrator
{
public:
    virtual ~Integrator() = default;

    virtual void Integrate(
        PhysicsState& State,
        float DeltaTime,
        const ForceFunction& CalculateForce) = 0;
};