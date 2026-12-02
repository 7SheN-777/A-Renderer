// PhysicsWorld3D 管理刚体的挂载与卸载，每个固定步推进位姿和速度，然后调用三维接触求解器。

#pragma once

#include "RigidBody3D.h"
#include <vector>

class SceneObject3D;

class PhysicsWorld3D
{
public:
    PhysicsWorld3D() = default;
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
    double m_accumulator = 0;
};
