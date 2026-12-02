// GravityModel3D 为当前固定步累加引力；UniformGravity3D 表示处处相同的重力场。
// NewtonianGravity3D 对每对动态刚体计算相互吸引的质心力。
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

class NewtonianGravity3D final : public GravityModel3D
{
public:
    NewtonianGravity3D(double gravitationalConstant, double softeningLength)
        : m_g(gravitationalConstant), m_softening(softeningLength)
    {
        if (!std::isfinite(m_g) || m_g <= 0)
            throw std::invalid_argument("G must be finite and positive");
        if (!std::isfinite(m_softening) || m_softening < 0)
            throw std::invalid_argument("softeningLength must be finite and nonnegative");
    }

    void AccumulateForces(const std::vector<SceneObject3D*>& objects) const override
    {
        for (size_t i = 0; i < objects.size(); ++i)
        {
            auto& a = *objects[i]->Body();
            if (a.InverseMass() == 0) continue;
            const Vec3f pa = objects[i]->position;
            for (size_t j = i + 1; j < objects.size(); ++j)
            {
                auto& b = *objects[j]->Body();
                if (b.InverseMass() == 0) continue;
                const Vec3f pb = objects[j]->position;
                const double dx = double(pb.x) - pa.x;
                const double dy = double(pb.y) - pa.y;
                const double dz = double(pb.z) - pa.z;
                if (dx == 0 && dy == 0 && dz == 0) continue; // No attraction direction.

                const double distance = std::hypot(std::sqrt(dx*dx + dy*dy + dz*dz), m_softening);
                const double invMassProduct = double(a.InverseMass()) * b.InverseMass();
                const double scale = m_g / invMassProduct / distance / distance / distance;
                const Vec3f force{float(dx * scale), float(dy * scale), float(dz * scale)};
                a.AddForce(force);
                b.AddForce(force * -1.0f);
            }
        }
    }

private:
    double m_g;
    double m_softening;
};
