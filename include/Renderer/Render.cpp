#include "Render.h"
#include <cmath>
// ---------------- Camera2D ----------------

Vec2f Camera2D::WorldToScreen(
    Vec2f world,
    int screenWidth,
    int screenHeight
) const
{
    const float dx = (world.x - center.x) * zoom;
    const float dy = (world.y - center.y) * zoom;

    return Vec2f{
        float(screenWidth) * 0.5f + dx,
        float(screenHeight) * 0.5f + (yUp ? -dy : dy)
    };
}

// ---------------- Renderer ----------------

void Renderer::BeginFrame(Color clearColor)
{
    if (!Ready()) return;

    FrameBuffer* fb = m_rasterizer.GetFrameBuffer();

    fb->Clear(clearColor);
    fb->ClearDepth();
}

Vertex Renderer::ToScreen(const Vertex2f& v) const
{
    const Vec2f s = WorldToScreen(v.position);

    Vertex out;

    out.position = Vec2i{
        int(roundf(s.x)),
        int(roundf(s.y))
    };

    out.depth = v.depth;
    out.color = v.color;

    return out;
}

void Renderer::DrawLine(
    const Vertex2f& v0,
    const Vertex2f& v1
)
{
    if (!Ready()) return;

    m_rasterizer.DrawLine(
        ToScreen(v0),
        ToScreen(v1)
    );
}

void Renderer::DrawLine(
    Vec2f a,
    Vec2f b,
    float depth,
    Color color
)
{
    const Vertex2f v0{ a, depth, color };
    const Vertex2f v1{ b, depth, color };

    DrawLine(v0, v1);
}

void Renderer::DrawDisc(
    Vec2f centerWorld,
    float radius,
    float depth,
    Color color
)
{
    if (!Ready()) return;

    const Vec2f c = WorldToScreen(centerWorld);

    m_rasterizer.DrawDisc(
        c,
        radius * m_camera.zoom,
        depth,
        color
    );
}

void Renderer::DrawTriangle(
    const Vertex2f& v0,
    const Vertex2f& v1,
    const Vertex2f& v2
)
{
    if (!Ready()) return;

    m_rasterizer.DrawTriangle(
        ToScreen(v0),
        ToScreen(v1),
        ToScreen(v2)
    );
}

Rect2f Renderer::GetWorldBounds() const
{
    const float HalfWidth = static_cast<float>(GetWidth()) * 0.5f / m_camera.zoom;
    const float HalfHeight = static_cast<float>(GetHeight()) * 0.5f / m_camera.zoom;

    return Rect2f{
        m_camera.center.x - HalfWidth,
        m_camera.center.x + HalfWidth,
        m_camera.center.y - HalfHeight,
        m_camera.center.y + HalfHeight
    };
}
