#include "PhysicsWorld3D.h"
#include "GravityModel3D.h"
#include "Scene/Objects/SceneObject3D.h"
#include <algorithm>
#include <stdexcept>

#include "InertiaTensor.h"
#include "Physics/Solver/ContactSolver3D.h"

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

PhysicsWorld3D::PhysicsWorld3D() : m_gravity(std::make_unique<UniformGravity3D>()) {}

void PhysicsWorld3D::SetGravityModel(std::unique_ptr<GravityModel3D> model)
{
    if (!model) throw std::invalid_argument("Gravity model must be present");
    m_gravity = std::move(model);
}

PhysicsWorld3D::~PhysicsWorld3D()
{
    while (!m_objects.empty())
        Detach(*m_objects.back());
}

RigidBody3D& PhysicsWorld3D::AttachDynamic(SceneObject3D& object, float mass)
{
    if (!(mass > 0 && std::isfinite(mass) && std::isfinite(1.0f / mass)))
        throw std::invalid_argument("Dynamic body mass must have a finite positive inverse");
    return Attach(object, 1.0f / mass);
}

RigidBody3D& PhysicsWorld3D::AttachStatic(SceneObject3D& object)
{
    return Attach(object, 0);
}

RigidBody3D& PhysicsWorld3D::Attach(SceneObject3D& object, float inverseMass)
{
    if (object.m_physicsWorld)
        throw std::logic_error("Object already has a rigid body");

    m_objects.push_back(&object);
    auto& body = object.m_body.emplace();
    body.m_inverseMass = inverseMass;
    const Vec3f h = object.HalfExtents();
    body.m_localInverseInertia = {3*inverseMass / (h.y*h.y + h.z*h.z),
                                  3*inverseMass / (h.x*h.x + h.z*h.z),
                                  3*inverseMass / (h.x*h.x + h.y*h.y)};
    object.m_physicsWorld = this;
    return body;
}

void PhysicsWorld3D::Detach(SceneObject3D& object)
{
    if (object.m_physicsWorld != this) return;
    m_objects.erase(std::find(m_objects.begin(), m_objects.end(), &object));
    object.m_physicsWorld = nullptr;
    object.m_body.reset();
}

void PhysicsWorld3D::Update(double elapsedSeconds)
{
    if (!(elapsedSeconds > 0 && std::isfinite(elapsedSeconds))) return;
    constexpr double step = 1.0 / 120.0;
    // Bound catch-up after a debugger pause or a long window stall.
    m_accumulator += (std::min)(elapsedSeconds, 0.25);
    while (m_accumulator + 1e-9 >= step)
    {
        Step(static_cast<float>(step));
        m_accumulator -= step;
    }
}

void PhysicsWorld3D::Step(float dt)
{
    m_gravity->AccumulateForces(m_objects);
    for (SceneObject3D* object : m_objects)
    {
        auto& body = *object->m_body;
        if (body.m_inverseMass > 0)
        {
            const Vec3f acceleration = body.m_force * body.m_inverseMass;
            body.m_velocity = body.m_velocity + acceleration * dt;
            object->position = object->position + body.m_velocity * dt;
            AdvanceOrientation(*object, body, dt);
        }
        body.m_force = {};
    }

    ContactSolver3D::Solve(m_objects);
}
