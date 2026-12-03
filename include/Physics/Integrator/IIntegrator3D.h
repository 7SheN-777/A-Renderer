// A fixed-step integrator chooses the states at which to evaluate forces.
#pragma once
#include "Physics/Forces/IForceGenerator3D.h"
#include <functional>

using EvaluateForces3D = std::function<void(const std::vector<BodyState3D>&, std::vector<BodyLoad3D>&)>;
class IIntegrator3D
{
public:
    virtual ~IIntegrator3D() = default;
    virtual void Step(const std::vector<SceneObject3D*>& bodies, float dt, const EvaluateForces3D& evaluate) = 0;
};
