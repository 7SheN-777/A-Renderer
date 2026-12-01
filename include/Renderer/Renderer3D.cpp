#include "Renderer3D.h"

Mat4x4 Camera3D::ViewProjection() const
{
    const Vec3f back = Normalize(position - target);
    const Vec3f upHint = std::abs(back.y) > 0.999f ? Vec3f{0, 0, 1} : Vec3f{0, 1, 0};
    const Vec3f right = Normalize(Cross(upHint, back));
    const Vec3f up = Cross(back, right);
    const Mat4x4 view{{
        {right.x, right.y, right.z, -Dot(right, position)},
        {up.x, up.y, up.z, -Dot(up, position)},
        {back.x, back.y, back.z, -Dot(back, position)},
        {0, 0, 0, 1}
    }};
    // Right-handed view, column vectors, normalized depth from zero to one.
    const float f = 1.0f / std::tan(verticalFov * 0.5f);
    const float z = farPlane / (nearPlane - farPlane);
    const Mat4x4 projection{{
        {f / aspect, 0, 0, 0}, {0, f, 0, 0},
        {0, 0, z, nearPlane * z}, {0, 0, -1, 0}
    }};
    return Multiply(projection, view);
}

namespace
{
    // Signed homogeneous plane distances are nonnegative inside the frustum.
    constexpr Vec4f planes[] = {
        {1,0,0,1}, {-1,0,0,1}, {0,1,0,1}, {0,-1,0,1}, {0,0,1,0}, {0,0,-1,1}
    };

    void ClipPlane(const std::vector<Vec4f>& input, Vec4f plane, std::vector<Vec4f>& output)
    {
        output.clear();
        Vec4f a = input.back();
        float da = Dot(a, plane);
        for (Vec4f b : input)
        {
            const float db = Dot(b, plane);
            if ((da < 0 && db > 0) || (da > 0 && db < 0))
            {
                const float t = da / (da - db);
                output.push_back({a.x + (b.x-a.x)*t, a.y + (b.y-a.y)*t,
                                  a.z + (b.z-a.z)*t, a.w + (b.w-a.w)*t});
            }
            if (db >= 0)
                output.push_back(b);
            a = b;
            da = db;
        }
    }

    Vertex ToScreen(Vec4f p, int width, int height, Color color)
    {
        const float x = (1 + p.x / p.w) * 0.5f * (width - 1);
        const float y = (1 - p.y / p.w) * 0.5f * (height - 1);
        return {{int(std::lround(x)), int(std::lround(y))}, p.z / p.w, color};
    }
}

void Renderer3D::DrawMesh(const Mesh3D& mesh, const Mat4x4& model, const Camera3D& camera)
{
    if (!m_rasterizer.Ready())
        return;

    const Mat4x4 transform = Multiply(camera.ViewProjection(), model);
    std::vector<Vec4f> vertices;
    vertices.reserve(mesh.positions.size());
    for (Vec3f p : mesh.positions)
        vertices.push_back(Multiply(transform, Vec4f{p.x, p.y, p.z, 1}));

    const int width = m_rasterizer.GetWidth();
    const int height = m_rasterizer.GetHeight();
    std::vector<Vec4f> polygon, scratch;
    for (const auto& face : mesh.triangles)
    {
        const auto& i = face.indices;
        if (i[0] >= vertices.size() || i[1] >= vertices.size() || i[2] >= vertices.size())
            continue;
        polygon = {vertices[i[0]], vertices[i[1]], vertices[i[2]]};
        for (Vec4f plane : planes)
        {
            ClipPlane(polygon, plane, scratch);
            polygon.swap(scratch);
            if (polygon.size() < 3)
                break;
        }
        for (size_t j = 2; j < polygon.size(); ++j)
        {
            m_rasterizer.DrawTriangle(ToScreen(polygon[0], width, height, face.color),
                                      ToScreen(polygon[j-1], width, height, face.color),
                                      ToScreen(polygon[j], width, height, face.color));
        }
    }
}
