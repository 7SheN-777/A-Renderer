#include "World3D.h"

World3D::World3D(FrameBuffer& target, const std::filesystem::path& sceneFile)
    : m_target(target), m_renderer(target), m_scene(sceneFile)
{
    m_camera.position = Vec3f{std::sin(0.55f), 0.45f, std::cos(0.55f)} * 6.5f;
}

void World3D::OnResize(int width, int height)
{
    if (width > 0 && height > 0)
        m_camera.aspect = float(width) / float(height);
}

void World3D::Update(float deltaTime)
{
    m_scene.Update(deltaTime);
    if (!GetActiveWindow()) return;

    auto down = [](int key) { return GetKeyState(key) < 0; };
    constexpr float turnSpeed = 1.5f; // radians per second
    const int yaw = down(VK_RIGHT) - down(VK_LEFT);
    const int pitch = down(VK_UP) - down(VK_DOWN);
    if (yaw || pitch)
        m_camera.Turn(yaw * turnSpeed * deltaTime, pitch * turnSpeed * deltaTime);

    const Vec2f movement{float(down('D') - down('A')), float(down('W') - down('S'))};
    if (movement.x || movement.y)
    {
        constexpr float moveSpeed = 4.0f; // world units per second
        const Vec2f step = Normalize(movement) * (moveSpeed * deltaTime);
        m_camera.MoveLocal(step.x, step.y);
    }
}

void World3D::OnMouseLook(int dx, int dy)
{
    constexpr float radiansPerPixel = 0.003f;
    m_camera.Turn(dx * radiansPerPixel, -dy * radiansPerPixel);
}

void World3D::OnKeyPressed(unsigned int key)
{
    if (key == 'B') m_showBounds = !m_showBounds;
}

void World3D::Render()
{
    m_target.Clear({18, 28, 44, 255});
    m_target.ClearDepth();
    m_renderer.BeginBatch();
    m_scene.Draw(m_renderer, m_camera);
    if (m_showBounds) m_scene.DrawBounds(m_renderer, m_camera);
    m_renderer.EndBatch();
}
