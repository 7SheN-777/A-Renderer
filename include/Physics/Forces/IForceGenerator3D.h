// Force generators read a trial state and add world-space forces and torques.
#pragma once
#include "Physics/Collision/OBB.h"
#include <vector>

class SceneObject3D;
struct BodyState3D
{
    const SceneObject3D* identity;
    OBB pose;
    Vec3f velocity, angularVelocity;
    float inverseMass;
};

struct BodyLoad3D
{
    Vec3f force{}, torque{};
    void AddAtOffset(Vec3f applied, Vec3f offset)
    {
        force = force + applied;
        torque = torque + Cross(offset, applied);
    }
};

class IForceGenerator3D
{
public:
    virtual ~IForceGenerator3D() = default;
    virtual void Accumulate(const std::vector<BodyState3D>& state,
                            std::vector<BodyLoad3D>& loads) const = 0;
    virtual bool References(const SceneObject3D&) const { return false; }
};
