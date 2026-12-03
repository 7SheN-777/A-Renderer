// PhysicsWorld3D 管理刚体的挂载与卸载，每个固定步推进位姿和速度，然后调用三维接触求解器。

#pragma once

#include "RigidBody3D.h"
#include <vector>
#include <memory>

#include "GravityModel3D.h"
#include "Physics/Integrator/IIntegrator3D.h"

class SceneObject3D;

class PhysicsWorld3D
{
public:
    PhysicsWorld3D();
    void SetGravityModel(std::unique_ptr<GravityModel3D> model);
    void AddForceGenerator(std::unique_ptr<IForceGenerator3D> generator);
    void SetIntegrator(std::unique_ptr<IIntegrator3D> integrator);
    ~PhysicsWorld3D();
    PhysicsWorld3D(const PhysicsWorld3D&) = delete;
    PhysicsWorld3D& operator=(const PhysicsWorld3D&) = delete;

    RigidBody3D& AttachDynamic(SceneObject3D& object, float mass);
    RigidBody3D& AttachStatic(SceneObject3D& object);
    void Detach(SceneObject3D& object);
    void Update(double elapsedSeconds);

private:
    RigidBody3D& Attach(SceneObject3D& object, float inverseMass);
    void Step(float dt);

    std::vector<SceneObject3D*> m_objects;
    std::unique_ptr<GravityModel3D> m_gravity;
    std::vector<std::unique_ptr<IForceGenerator3D>> m_generators;
    std::unique_ptr<IIntegrator3D> m_integrator;
    double m_accumulator = 0;
};
