// Hooke spring with local anchors and optional axial damping.
#pragma once
#include "IForceGenerator3D.h"
#include <stdexcept>

class SpringForce3D final : public IForceGenerator3D
{
public:
    SpringForce3D(const SceneObject3D& a, Vec3f anchorA, const SceneObject3D& b, Vec3f anchorB,
                  float restLength, float stiffness, float damping = 0)
        : a_(&a), b_(&b), anchorA_(anchorA), anchorB_(anchorB),
          length_(restLength), stiffness_(stiffness), damping_(damping)
    {
        for (float parameter : {restLength, stiffness, damping})
            if (!std::isfinite(parameter) || parameter < 0)
                throw std::invalid_argument("Invalid spring parameter");
        if (a_ == b_) throw std::invalid_argument("Spring requires two bodies");
    }
    bool References(const SceneObject3D& object) const override { return &object == a_ || &object == b_; }
    void Accumulate(const std::vector<BodyState3D>& state, std::vector<BodyLoad3D>& loads) const override
    {
        size_t a = state.size(), b = state.size();
        for (size_t i = 0; i < state.size(); ++i)
        {
            if (state[i].identity == a_) a = i;
            if (state[i].identity == b_) b = i;
        }
        if (a == state.size() || b == state.size()) return;
        auto offset = [](const OBB& pose, Vec3f local) {
            return pose.axes[0]*local.x + pose.axes[1]*local.y + pose.axes[2]*local.z;
        };
        const Vec3f ra = offset(state[a].pose, anchorA_), rb = offset(state[b].pose, anchorB_);
        const Vec3f separation = (state[b].pose.center - state[a].pose.center) + rb - ra;
        const float distance = Length(separation);
        if (distance == 0) return;
        const Vec3f direction = separation / distance;
        const Vec3f va = state[a].velocity + Cross(state[a].angularVelocity, ra);
        const Vec3f vb = state[b].velocity + Cross(state[b].angularVelocity, rb);
        const Vec3f force = direction * (stiffness_*(distance-length_) + damping_*Dot(vb-va,direction));
        loads[a].AddAtOffset(force, ra);
        loads[b].AddAtOffset(force * -1.f, rb);
    }
private:
    const SceneObject3D *a_, *b_;
    Vec3f anchorA_, anchorB_;
    float length_, stiffness_, damping_;
};
