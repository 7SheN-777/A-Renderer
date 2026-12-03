#include "PhysicsWorld3D.h"
#include "GravityModel3D.h"
#include "Scene/Objects/SceneObject3D.h"
#include <algorithm>
#include <stdexcept>

#include "Physics/Integrator/SemiImplicitEuler3D.h"
#include "Physics/Solver/ContactSolver3D.h"

PhysicsWorld3D::PhysicsWorld3D() : m_integrator(std::make_unique<SemiImplicitEuler3D>())
{
    SetGravityModel(std::make_unique<UniformGravity3D>());
}

void PhysicsWorld3D::SetGravityModel(std::unique_ptr<GravityModel3D> model)
{
    if (!model) throw std::invalid_argument("Gravity model must be present");
    m_gravity = std::move(model);
}

void PhysicsWorld3D::AddForceGenerator(std::unique_ptr<IForceGenerator3D> generator)
{
    if (!generator) throw std::invalid_argument("Missing force generator");
    m_generators.push_back(std::move(generator));
}

void PhysicsWorld3D::SetIntegrator(std::unique_ptr<IIntegrator3D> integrator)
{
    if (!integrator) throw std::invalid_argument("Missing integrator");
    m_integrator = std::move(integrator);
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
    m_generators.erase(std::remove_if(m_generators.begin(), m_generators.end(),
        [&](const auto& generator) { return generator->References(object); }), m_generators.end());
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
    m_integrator->Step(m_objects, dt, [&](const std::vector<BodyState3D>& state, std::vector<BodyLoad3D>& loads) {
        loads.assign(state.size(), {});
        for (size_t i = 0; i < state.size(); ++i)
            loads[i].force = state[i].identity->Body()->m_force;
        m_gravity->Accumulate(state, loads);
        for (const auto& generator : m_generators)
            generator->Accumulate(state, loads);
    });
    for (auto* object : m_objects) object->Body()->m_force = {};
    ContactSolver3D::Solve(m_objects);
}
