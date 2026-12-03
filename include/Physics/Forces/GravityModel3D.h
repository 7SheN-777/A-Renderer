// Uniform and pairwise Newtonian gravitational forces.
#pragma once
#include "IForceGenerator3D.h"
#include <stdexcept>

class GravityModel3D : public IForceGenerator3D {};

class UniformGravity3D final : public GravityModel3D
{
public:
    explicit UniformGravity3D(Vec3f field = {0, -9.81f, 0}) : m_field(field) {}

    void Accumulate(const std::vector<BodyState3D>& state, std::vector<BodyLoad3D>& loads) const override
    {
        for (size_t i = 0; i < state.size(); ++i)
        {
            const float inverseMass = state[i].inverseMass;
            if (inverseMass > 0)
                loads[i].force = loads[i].force + m_field / inverseMass; // F = m * g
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

    void Accumulate(const std::vector<BodyState3D>& state, std::vector<BodyLoad3D>& loads) const override
    {
        for (size_t i = 0; i < state.size(); ++i)
        {
            auto& a = state[i];
            if (a.inverseMass == 0) continue;
            const Vec3f pa = a.pose.center;
            for (size_t j = i + 1; j < state.size(); ++j)
            {
                auto& b = state[j];
                if (b.inverseMass == 0) continue;
                const Vec3f pb = b.pose.center;
                const double dx = double(pb.x) - pa.x;
                const double dy = double(pb.y) - pa.y;
                const double dz = double(pb.z) - pa.z;
                if (dx == 0 && dy == 0 && dz == 0) continue; // No attraction direction.

                const double distance = std::hypot(std::sqrt(dx*dx + dy*dy + dz*dz), m_softening);
                const double invMassProduct = double(a.inverseMass) * b.inverseMass;
                const double scale = m_g / invMassProduct / distance / distance / distance;
                const Vec3f force{float(dx * scale), float(dy * scale), float(dz * scale)};
                loads[i].force = loads[i].force + force;
                loads[j].force = loads[j].force - force;
            }
        }
    }

private:
    double m_g;
    double m_softening;
};
