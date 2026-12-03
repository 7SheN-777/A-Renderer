#include "SplitIntegrator3D.h"
#include "Scene/Objects/SceneObject3D.h"
#include "Physics/Dynamics/InertiaTensor.h"

namespace
{
    void AdvanceOrientation(SceneObject3D& object, RigidBody3D& body, float dt)
    {
        const Vec3f omega = body.AngularVelocity();
        const float speed = Length(omega);
        if (speed == 0) return;

        const OBB oldPose = object.Bounds();
        const Vec3f inv = body.LocalInverseInertia();
        const Vec3f momentum = ApplyTensor(oldPose, {1/inv.x, 1/inv.y, 1/inv.z}, omega);
        const Vec3f axis = omega / speed;
        const float c = std::cos(speed * dt), s = std::sin(speed * dt);
        auto rotate = [&](Vec3f v) {
            return v*c + Cross(axis,v)*s + axis*(Dot(axis,v)*(1-c));
        };
        const Vec3f x = Normalize(rotate(oldPose.axes[0]));
        const Vec3f z = Normalize(Cross(x, rotate(oldPose.axes[1])));
        const Vec3f y = Cross(z, x);
        object.orientation = {{{x.x,y.x,z.x,0}, {x.y,y.y,z.y,0},
                               {x.z,y.z,z.z,0}, {0,0,0,1}}};
        body.SetAngularVelocity(ApplyTensor(object.Bounds(), inv, momentum));
    }
}

void SplitIntegrator3D::Kick(const std::vector<SceneObject3D*>& bodies, float dt, const EvaluateForces3D& evaluate)
{
    state.clear();
    for (const auto* object : bodies)
    {
        const auto& body = *object->Body();
        state.push_back({object, object->Bounds(), body.Velocity(), body.AngularVelocity(), body.InverseMass()});
    }
    evaluate(state, loads);
    for (size_t i = 0; i < bodies.size(); ++i)
    {
        auto& object = *bodies[i];
        auto& body = *object.Body();
        if (body.InverseMass() == 0) continue;
        body.SetVelocity(body.Velocity() + (loads[i].force * body.InverseMass()) * dt);
        body.SetAngularVelocity(body.AngularVelocity() + ApplyTensor(state[i].pose, body.LocalInverseInertia(), loads[i].torque) * dt);
    }
}

void SplitIntegrator3D::Drift(const std::vector<SceneObject3D*>& bodies, float dt)
{
    for (auto* object : bodies)
    {
        auto& body = *object->Body();
        if (body.InverseMass() == 0) continue;
        object->position = object->position + body.Velocity() * dt;
        AdvanceOrientation(*object, body, dt);
    }
}
