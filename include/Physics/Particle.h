// Particle2D 保存单个二维粒子的运动状态、质量和半径，并利用前后两个物理步的位置计算绘制位置。

#pragma once
#include "CoreMath.h"

class Particle2D
{
public:
    // Physical properties
    float radius;
    float mass;
    bool bIsStatic;

    // Physical state
    Vec2f previousPosition;
    Vec2f position;
    Vec2f velocity;
    Vec2f acceleration;

	// Accumulated force for the current time step
    Vec2f force{ 0.0f, 0.0f };

    Particle2D(
        float Radius,
        float Mass,
        Vec2f Position,
        Vec2f Velocity = Vec2f{ 0.0f, 0.0f },
        Vec2f Acceleration = Vec2f{ 0.0f, 0.0f },
        bool IsStatic = false
    )
        : radius(Radius),
        mass(Mass),
        bIsStatic(IsStatic),
        previousPosition(Position),
        position(Position),
        velocity(Velocity),
        acceleration(Acceleration)
    {
    }

    // 获取插值后的位置
    Vec2f GetInterpolatedPosition(float Alpha) const
    {
        return previousPosition +
            (position - previousPosition) * Alpha;
    }
};