#include "Leapfrog3D.h"

void Leapfrog3D::Step(const std::vector<SceneObject3D*>& bodies, float dt, const EvaluateForces3D& evaluate)
{
    Drift(bodies, dt * 0.5f);
    Kick(bodies, dt, evaluate);
    Drift(bodies, dt * 0.5f);
}
