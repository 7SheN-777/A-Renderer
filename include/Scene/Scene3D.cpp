#include "Scene3D.h"
#include "Renderer/BoundsOverlay.h"

void Scene3D::Update(float deltaTime)
{
    m_physics.Update(deltaTime);

}

void Scene3D::Draw(Renderer3D& renderer, const Camera3D& camera) const
{
    for (const auto& object : m_objects)
        renderer.DrawMesh(object->Mesh(), object->ModelMatrix(), camera);
}

void Scene3D::DrawBounds(Renderer3D& renderer, const Camera3D& camera) const
{
    const auto viewProjection = camera.ViewProjection();
    for (const auto& object : m_objects)
        DrawOBBOutline(renderer, object->Bounds(), viewProjection);
}
