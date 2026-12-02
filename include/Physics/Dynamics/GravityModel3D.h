// GravityModel3D 为当前固定步累加引力；UniformGravity3D 表示处处相同的重力场。
#pragma once

#include "Scene/Objects/SceneObject3D.h"

class GravityModel3D
{
public:
    virtual ~GravityModel3D() = default;
    virtual void AccumulateForces(const std::vector<SceneObject3D*>& objects) const = 0;
};

class UniformGravity3D final : public GravityModel3D
{
public:
    explicit UniformGravity3D(Vec3f field = {0, -9.81f, 0}) : m_field(field) {}

    void AccumulateForces(const std::vector<SceneObject3D*>& objects) const override
    {
        for (auto* object : objects)
        {
            auto& body = *object->Body();
            if (body.InverseMass() > 0)
                body.AddForce(m_field / body.InverseMass()); // F = m * g
        }
    }

private:
    Vec3f m_field;
};
