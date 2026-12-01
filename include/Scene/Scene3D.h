#pragma once

#include "Objects/SceneObject3D.h"
#include <deque>
#include "Physics/Dynamics/PhysicsWorld3D.h"

class Scene3D
{
public:
    Scene3D();
    void Update(float deltaTime);
    void Draw(Renderer3D& renderer, const Camera3D& camera) const;

    void DrawBounds(Renderer3D& renderer, const Camera3D& camera) const;

private:
    std::deque<Box3D> m_boxes; // Stable addresses while registering bodies.
    PhysicsWorld3D m_physics;
};
