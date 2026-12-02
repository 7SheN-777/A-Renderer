// RigidBody3D 保存单个刚体的质量与惯性参数、线速度、角速度、外力及接触材质参数；位姿由场景物体保存。

#pragma once

#include "CoreMath.h"
#include <stdexcept>

class RigidBody3D
{
public:
    float InverseMass() const { return m_inverseMass; }
    float Restitution() const { return m_restitution; }
    void SetRestitution(float value)
    {
        if (!(value >= 0 && value <= 1))
            throw std::invalid_argument("Restitution must be in [0, 1]");
        m_restitution = value;
    }

    float Friction() const { return m_friction; }
    void SetFriction(float value)
    {
        if (!std::isfinite(value) || value < 0)
            throw std::invalid_argument("Friction must be finite and nonnegative");
        m_friction = value;
    }

    Vec3f AngularVelocity() const { return m_angularVelocity; }
    void SetAngularVelocity(Vec3f radiansPerSecond) { m_angularVelocity = radiansPerSecond; }
    Vec3f LocalInverseInertia() const { return m_localInverseInertia; }

    Vec3f Velocity() const { return m_velocity; }
    void SetVelocity(Vec3f velocity) { m_velocity = velocity; }
    // Sum forces (newtons) for the next fixed physics step.
    void AddForce(Vec3f force) { m_force = m_force + force; }

private:
    friend class PhysicsWorld3D;
    float m_inverseMass = 0; // Zero denotes a static body.
    float m_restitution = 0;
    float m_friction = 0;
    Vec3f m_localInverseInertia{};
    Vec3f m_angularVelocity{}; // World space, radians per second.
    Vec3f m_velocity{};
    Vec3f m_force{};
};
