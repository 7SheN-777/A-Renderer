// Semi-implicit Euler: full kick followed by a full drift.
#pragma once
#include "SplitIntegrator3D.h"

class SemiImplicitEuler3D final : public SplitIntegrator3D
{
public:
    void Step(const std::vector<SceneObject3D*>& bodies, float dt, const EvaluateForces3D& evaluate) override;
};
