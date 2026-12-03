#include "VelocityVerlet3D.h"

void VelocityVerlet3D::Step(const std::vector<SceneObject3D*>& bodies, float dt, const EvaluateForces3D& evaluate)
{
    Kick(bodies, dt * 0.5f, evaluate);
    Drift(bodies, dt);
    Kick(bodies, dt * 0.5f, evaluate);
}
