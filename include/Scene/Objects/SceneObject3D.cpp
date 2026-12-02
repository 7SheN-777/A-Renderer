#include "SceneObject3D.h"
#include "Physics/Dynamics/PhysicsWorld3D.h"
#include <stdexcept>

SceneObject3D::~SceneObject3D()
{
    if (m_physicsWorld) m_physicsWorld->Detach(*this);
}

Box3D::Box3D(Vec3f halfExtents) : SceneObject3D(halfExtents)
{
    const auto [x, y, z] = halfExtents;
    if (!(x > 0 && y > 0 && z > 0 && std::isfinite(x) && std::isfinite(y) && std::isfinite(z)))
        throw std::invalid_argument("Box half-extents must be finite and positive");

    m_mesh.positions = {
        {-x,-y,-z}, {x,-y,-z}, {x,y,-z}, {-x,y,-z},
        {-x,-y, z}, {x,-y, z}, {x,y, z}, {-x,y, z}
    };
    auto addFace = [this](size_t a, size_t b, size_t c, size_t d, Color color)
    {
        m_mesh.triangles.push_back({{a,b,c}, color});
        m_mesh.triangles.push_back({{a,c,d}, color});
    };
    addFace(4,5,6,7, {51,178,189,255});
    addFace(1,0,3,2, {240,165,72,255});
    addFace(5,1,2,6, {70,111,201,255});
    addFace(0,4,7,3, {205,85,99,255});
    addFace(7,6,2,3, {143,213,190,255});
    addFace(0,1,5,4, {168,121,195,255});
}

Sphere3D::Sphere3D(float radius, Color color) : SceneObject3D({radius, radius, radius}), m_radius(radius)
{
    if (!(radius > 0 && std::isfinite(radius)))
        throw std::invalid_argument("Sphere radius must be finite and positive");

    constexpr size_t slices = 64;
    constexpr size_t stacks = 40;
    constexpr float pi = 3.14159265f;
    m_mesh.positions.push_back({0, radius, 0});
    for (size_t ring = 1; ring < stacks; ++ring)
    {
        const float latitude = pi * ring / stacks;
        for (size_t slice = 0; slice < slices; ++slice)
        {
            const float longitude = 2 * pi * slice / slices;
            m_mesh.positions.push_back(Vec3f{std::sin(latitude) * std::cos(longitude),
                std::cos(latitude), std::sin(latitude) * std::sin(longitude)} * radius);
        }
    }
    const size_t bottom = m_mesh.positions.size();
    m_mesh.positions.push_back({0, -radius, 0});

    // Sample the radial normal at each vertex for continuous surface shading.
    const Vec3f light = Normalize(Vec3f{-1, 2, 1});
    for (Vec3f p : m_mesh.positions)
    {
        const Vec3f normal = p / radius;
        const float shade = 0.48f + 0.52f * Max(0.0f, Dot(normal, light));
        m_mesh.vertexColors.push_back({uint8_t(color.r * shade),
            uint8_t(color.g * shade), uint8_t(color.b * shade), color.a});
    }
    auto triangle = [&](size_t a, size_t b, size_t c)
    {
        m_mesh.triangles.push_back({{a,b,c}, color});
    };
    for (size_t slice = 0; slice < slices; ++slice)
    {
        const size_t next = (slice + 1) % slices;
        size_t a = 1 + slice, b = 1 + next;
        triangle(0, b, a);
        for (size_t ring = 1; ring < stacks - 1; ++ring)
        {
            triangle(a, b, a + slices);
            triangle(b, b + slices, a + slices);
            a += slices;
            b += slices;
        }
        triangle(a, b, bottom);
    }
}
