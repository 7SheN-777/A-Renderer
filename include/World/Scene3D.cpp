#include "Scene3D.h"

Scene3D::Scene3D()
{
    m_box.position = {-1.4f, 0, 0};
    m_sphere.position = {1.4f, 0, 0};
}

void Scene3D::Update(float deltaTime)
{
    constexpr float turn = 6.2831853f;
    m_angle = std::fmod(m_angle + deltaTime * 0.6f, turn);
    m_box.orientation = Multiply(RotationY(m_angle), RotationX(0.3f * std::sin(m_angle)));
}

void Scene3D::Draw(Renderer3D& renderer, const Camera3D& camera) const
{
    renderer.DrawMesh(m_box.Mesh(), m_box.ModelMatrix(), camera);
    renderer.DrawMesh(m_sphere.Mesh(), m_sphere.ModelMatrix(), camera);
}
