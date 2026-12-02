// Camera3D 实现相机移动、转向和投影；Renderer3D 将网格与线框投影到屏幕。
// 内部 ClipVertex 携带裁剪坐标和颜色；Projected 缓存变换后的顶点、裁剪标记及屏幕顶点，供索引面复用。

#include "Renderer3D.h"

void Camera3D::Turn(float yawDelta, float pitchDelta)
{
    const Vec3f forward = Normalize(target - position);
    const float yaw = std::atan2(forward.x, -forward.z) + yawDelta;
    constexpr float maxPitch = 1.48352986f; // 85 degrees.
    const float pitch = Clamp(std::asin(Clamp(forward.y, -1.0f, 1.0f)) + pitchDelta,
                              -maxPitch, maxPitch);
    const float horizontal = std::cos(pitch);
    target = position + Vec3f{horizontal * std::sin(yaw), std::sin(pitch),
                              -horizontal * std::cos(yaw)};
}

void Camera3D::MoveLocal(float rightDistance, float forwardDistance)
{
    const Vec3f forward = Normalize(target - position);
    const Vec3f right = Normalize(Cross(forward, Vec3f{0, 1, 0}));
    const Vec3f offset = right * rightDistance + forward * forwardDistance;
    position = position + offset;
    target = target + offset;
}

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

    struct ClipVertex
    {
        Vec4f position;
        Vec4f color;
    };

    Vec4f Lerp4(Vec4f a, Vec4f b, float t)
    {
        return {a.x + (b.x-a.x)*t, a.y + (b.y-a.y)*t,
                a.z + (b.z-a.z)*t, a.w + (b.w-a.w)*t};
    }

    void ClipPlane(const std::vector<ClipVertex>& input, Vec4f plane, std::vector<ClipVertex>& output)
    {
        output.clear();
        ClipVertex a = input.back();
        float da = Dot(a.position, plane);
        for (ClipVertex b : input)
        {
            const float db = Dot(b.position, plane);
            if ((da < 0 && db > 0) || (da > 0 && db < 0))
            {
                const float t = da / (da - db);
                output.push_back({Lerp4(a.position, b.position, t), Lerp4(a.color, b.color, t)});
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

void Renderer3D::DrawOverlayLine(Vec4f a, Vec4f b, Color color)
{
    if (!m_rasterizer.Ready()) return;
    for (Vec4f plane : planes)
    {
        const float da = Dot(a, plane), db = Dot(b, plane);
        if (da < 0 && db < 0) return;
        if ((da < 0) != (db < 0))
        {
            const Vec4f intersection = Lerp4(a, b, da / (da - db));
            if (da < 0) a = intersection;
            else b = intersection;
        }
    }
    if (a.w <= 0 || b.w <= 0) return;
    const int width = m_rasterizer.GetWidth(), height = m_rasterizer.GetHeight();
    m_rasterizer.DrawLine(ToScreen(a, width, height, color), ToScreen(b, width, height, color),
                          Rasterizer::LineMode::Overlay);
}

void Renderer3D::DrawMesh(const Mesh3D& mesh, const Mat4x4& model, const Camera3D& camera)
{
    if (!m_rasterizer.Ready())
        return;

    const Mat4x4 transform = Multiply(camera.ViewProjection(), model);
    const int width = m_rasterizer.GetWidth();
    const int height = m_rasterizer.GetHeight();
    struct Projected
    {
        Vec4f clip;
        unsigned outside;
        Vertex screen;
    };
    const bool shaded = mesh.vertexColors.size() == mesh.positions.size();
    std::vector<Projected> vertices;
    vertices.reserve(mesh.positions.size());
    for (size_t i = 0; i < mesh.positions.size(); ++i)
    {
        const Vec3f p = mesh.positions[i];
        const Vec4f clip = Multiply(transform, Vec4f{p.x, p.y, p.z, 1});
        unsigned mask = 0;
        for (unsigned plane = 0; plane < 6; ++plane)
            if (Dot(clip, planes[plane]) < 0) mask |= 1u << plane;
        const Color color = shaded ? mesh.vertexColors[i] : Color{};
        Vertex screen{};
        if (!mask) screen = ToScreen(clip, width, height, color);
        vertices.push_back({clip, mask, screen});
    }

    std::vector<ClipVertex> polygon, scratch;
    for (const auto& face : mesh.triangles)
    {
        const auto& i = face.indices;
        if (i[0] >= vertices.size() || i[1] >= vertices.size() || i[2] >= vertices.size())
            continue;
        const auto& a = vertices[i[0]];
        const auto& b = vertices[i[1]];
        const auto& c = vertices[i[2]];
        if (a.outside & b.outside & c.outside) continue;
        const unsigned crossing = a.outside | b.outside | c.outside;
        if (!crossing)
        {
            Vertex va = a.screen, vb = b.screen, vc = c.screen;
            if (!shaded) va.color = vb.color = vc.color = face.color;
            m_rasterizer.DrawTriangle(va, vb, vc);
            continue;
        }

        polygon.clear();
        for (size_t index : i)
        {
            const Color color = shaded ? mesh.vertexColors[index] : face.color;
            polygon.push_back({vertices[index].clip,
                {float(color.r), float(color.g), float(color.b), float(color.a)}});
        }
        for (unsigned plane = 0; plane < 6 && polygon.size() >= 3; ++plane)
        {
            if (!(crossing & (1u << plane))) continue;
            ClipPlane(polygon, planes[plane], scratch);
            polygon.swap(scratch);
        }
        auto screen = [&](const ClipVertex& v)
        {
            const auto& rgb = v.color;
            return ToScreen(v.position, width, height,
                {uint8_t(std::lround(rgb.x)), uint8_t(std::lround(rgb.y)),
                 uint8_t(std::lround(rgb.z)), uint8_t(std::lround(rgb.w))});
        };
        for (size_t j = 2; j < polygon.size(); ++j)
            m_rasterizer.DrawTriangle(screen(polygon[0]), screen(polygon[j-1]), screen(polygon[j]));
    }
}
