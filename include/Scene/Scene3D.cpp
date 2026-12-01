#include "Scene3D.h"
#include "Renderer/BoundsOverlay.h"

Scene3D::Scene3D()
{
    auto& floor = m_boxes.emplace_back(Vec3f{4.5f, 0.2f, 2.8f});
    floor.position = {0, -1.5f, 0};
    constexpr float friction = 0.2f;
    m_physics.AttachStatic(floor).SetFriction(friction);

    auto addBox = [&](Vec3f center, Vec3f halfExtents, Vec3f velocity, float tilt)
    {
        auto& box = m_boxes.emplace_back(halfExtents);
        box.position = center;
        box.orientation = RotationZ(tilt);
        auto& body = m_physics.AttachDynamic(box, 1.0f);
        body.SetFriction(friction);
        body.SetVelocity(velocity);
        body.SetRestitution(0.3f);
    };
    // Offset head-on impact, a sliding box, and a tilted box dropping onto the platform.
    addBox({-1.65f, 0.25f, 0.55f}, {0.45f,0.45f,0.45f}, {2.7f,0,0}, 0);
    addBox({ 0.05f, 0.55f, 0.25f}, {0.45f,0.45f,0.45f}, {-1,0,0}, 0.25f);
    addBox({0.85f,-0.9f,-0.75f}, {0.4f,0.4f,0.4f}, {-2,0,0}, 0);
    addBox({1.70f,-0.9f,-0.75f}, {0.4f,0.4f,0.4f}, {}, 0);
    addBox({1.25f, 1.65f,-0.65f}, {0.65f,0.35f,0.4f}, {}, 0.4f);
}

void Scene3D::Update(float deltaTime)
{
    m_physics.Update(deltaTime);

}

void Scene3D::Draw(Renderer3D& renderer, const Camera3D& camera) const
{
    for (const auto& object : m_boxes)
        renderer.DrawMesh(object.Mesh(), object.ModelMatrix(), camera);
}

void Scene3D::DrawBounds(Renderer3D& renderer, const Camera3D& camera) const
{
    const auto viewProjection = camera.ViewProjection();
    for (const auto& object : m_boxes)
        DrawOBBOutline(renderer, object.Bounds(), viewProjection);
}
