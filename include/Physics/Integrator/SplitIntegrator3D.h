// Shared whole-system force kicks and free drifts for fixed-step 3D integration.
#pragma once
#include "IIntegrator3D.h"

class SplitIntegrator3D : public IIntegrator3D
{
protected:
    void Kick(const std::vector<SceneObject3D*>& bodies, float duration, const EvaluateForces3D& evaluate);
    void Drift(const std::vector<SceneObject3D*>& bodies, float duration);
private:
    std::vector<BodyState3D> state;
    std::vector<BodyLoad3D> loads;
};
