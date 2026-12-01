#pragma once

#include "SceneObject3D.h"

class Scene3D
{
public:
    Scene3D();
    void Update(float deltaTime);
    void Draw(Renderer3D& renderer, const Camera3D& camera) const;

private:
    Box3D m_box{{0.8f, 0.8f, 0.8f}};
    Sphere3D m_sphere{0.9f};
    float m_angle = 0;
};
