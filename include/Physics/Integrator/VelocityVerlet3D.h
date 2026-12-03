// Velocity Verlet in kick-drift-kick form.
#pragma once
#include "SplitIntegrator3D.h"

class VelocityVerlet3D final : public SplitIntegrator3D
{
public:
    void Step(const std::vector<SceneObject3D*>& bodies, float dt, const EvaluateForces3D& evaluate) override;
};
