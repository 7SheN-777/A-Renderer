// Integrator 定义二维积分接口，接收物理状态、步长和受力计算回调，由具体积分方法更新状态。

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