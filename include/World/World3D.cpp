#include "World3D.h"

World3D::World3D(FrameBuffer& target) : m_target(target), m_renderer(target)
{
    m_cube.positions = {
        {-1,-1,-1}, {1,-1,-1}, {1,1,-1}, {-1,1,-1},
        {-1,-1, 1}, {1,-1, 1}, {1,1, 1}, {-1,1, 1}
    };
    auto addFace = [this](size_t a, size_t b, size_t c, size_t d, Color color)
    {
        m_cube.triangles.push_back({{a,b,c}, color});
        m_cube.triangles.push_back({{a,c,d}, color});
    };
    addFace(4,5,6,7, {51,178,189,255});
    addFace(1,0,3,2, {240,165,72,255});
    addFace(5,1,2,6, {70,111,201,255});
    addFace(0,4,7,3, {205,85,99,255});
    addFace(7,6,2,3, {143,213,190,255});
    addFace(0,1,5,4, {168,121,195,255});
}

void World3D::OnResize(int width, int height)
{
    if (width > 0 && height > 0)
        m_camera.aspect = float(width) / float(height);
}

void World3D::Update(float deltaTime)
{
    constexpr float turn = 6.2831853f;
    m_angle = std::fmod(m_angle + deltaTime * 0.6f, turn);
    if (GetActiveWindow())
    {
        auto down = [](int key) { return GetKeyState(key) < 0; };
        m_orbit = std::fmod(m_orbit + (down(VK_RIGHT) - down(VK_LEFT)) * deltaTime, turn);
        m_distance = Clamp(m_distance + (down(VK_DOWN) - down(VK_UP)) * deltaTime * 3, 2.0f, 15.0f);
    }
    m_camera.position = m_camera.target +
        Vec3f{std::sin(m_orbit), 0.45f, std::cos(m_orbit)} * m_distance;
}

void World3D::Render()
{
    m_target.Clear({18, 28, 44, 255});
    m_target.ClearDepth();
    const Mat4x4 model = Multiply(RotationY(m_angle), RotationX(0.3f * std::sin(m_angle)));
    m_renderer.DrawMesh(m_cube, model, m_camera);
}
