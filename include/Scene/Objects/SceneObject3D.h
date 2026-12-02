// SceneObject3D 保存物体的位姿、网格和可选刚体组件，并从位姿生成模型矩阵和碰撞包围盒。
// Box3D 按半尺寸生成盒体网格；Sphere3D 按半径生成球面网格，两者复用基类的位姿与 OBB。

#pragma once

#include "Renderer3D.h"
#include "Physics/Dynamics/RigidBody3D.h"
#include "Physics/Collision/OBB.h"
#include <optional>

class PhysicsWorld3D;

// Geometry is centered at the local origin. Pose is shared by rendering and
// future physics code; dimensions are expressed in world units.
class SceneObject3D
{
public:
    virtual ~SceneObject3D();
    SceneObject3D(const SceneObject3D&) = delete;
    SceneObject3D& operator=(const SceneObject3D&) = delete;
    RigidBody3D* Body() { return m_body ? &*m_body : nullptr; }
    const RigidBody3D* Body() const { return m_body ? &*m_body : nullptr; }

    Vec3f position{};
    Mat4x4 orientation = Identity();

    OBB Bounds() const { return OBB::FromPose(position, orientation, m_halfExtents); }
    Vec3f HalfExtents() const { return m_halfExtents; }
    Mat4x4 ModelMatrix() const { return Multiply(Translation(position), orientation); }
    const Mesh3D& Mesh() const { return m_mesh; }

protected:
    explicit SceneObject3D(Vec3f halfExtents) : m_halfExtents(halfExtents) {}
    Mesh3D m_mesh;

private:
    Vec3f m_halfExtents;
    friend class PhysicsWorld3D;
    PhysicsWorld3D* m_physicsWorld = nullptr;
    std::optional<RigidBody3D> m_body;
};

class Box3D final : public SceneObject3D
{
public:
    explicit Box3D(Vec3f halfExtents);
};

class Sphere3D final : public SceneObject3D
{
public:
    explicit Sphere3D(float radius, Color color = {245,165,74,255});
    float Radius() const { return m_radius; }

private:
    float m_radius;
};
