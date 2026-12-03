#include "SemiImplicitEuler3D.h"

void SemiImplicitEuler3D::Step(const std::vector<SceneObject3D*>& bodies, float dt, const EvaluateForces3D& evaluate)
{
    Kick(bodies, dt, evaluate);
    Drift(bodies, dt);
}
