#include "World3D.h"

World3D::World3D(FrameBuffer& target) : m_target(target), m_renderer(target)
{}

void World3D::OnResize(int width, int height)
{
    if (width > 0 && height > 0)
        m_camera.aspect = float(width) / float(height);
}

void World3D::Update(float deltaTime)
{
    constexpr float turn = 6.2831853f;
    m_scene.Update(deltaTime);
    if (GetActiveWindow())
    {
        auto down = [](int key) { return GetKeyState(key) < 0; };
        m_orbit = std::fmod(m_orbit + (down(VK_RIGHT) - down(VK_LEFT)) * deltaTime, turn);
        m_distance = Clamp(m_distance + (down(VK_DOWN) - down(VK_UP)) * deltaTime * 3, 2.0f, 15.0f);
    }
    m_camera.position = m_camera.target +
        Vec3f{std::sin(m_orbit), 0.45f, std::cos(m_orbit)} * m_distance;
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
