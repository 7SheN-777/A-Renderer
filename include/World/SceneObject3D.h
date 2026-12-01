#pragma once

#include "Renderer3D.h"

// Geometry is centered at the local origin. Pose is shared by rendering and
// future physics code; dimensions are expressed in world units.
class SceneObject3D
{
public:
    Vec3f position{};
    Mat4x4 orientation = Identity();

    Mat4x4 ModelMatrix() const { return Multiply(Translation(position), orientation); }
    const Mesh3D& Mesh() const { return m_mesh; }

protected:
    SceneObject3D() = default;
    ~SceneObject3D() = default;
    Mesh3D m_mesh;
};

class Box3D final : public SceneObject3D
{
public:
    explicit Box3D(Vec3f halfExtents);
    Vec3f HalfExtents() const { return m_halfExtents; }

private:
    Vec3f m_halfExtents;
};

class Sphere3D final : public SceneObject3D
{
public:
    explicit Sphere3D(float radius);
    float Radius() const { return m_radius; }

private:
    float m_radius;
};
