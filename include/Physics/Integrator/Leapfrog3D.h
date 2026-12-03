// Drift-kick-drift leapfrog evaluates gravity at the midpoint positions.
#pragma once
#include "SplitIntegrator3D.h"

class Leapfrog3D final : public SplitIntegrator3D
{
public:
    void Step(const std::vector<SceneObject3D*>& bodies, float dt, const EvaluateForces3D& evaluate) override;
};
