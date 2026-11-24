#include "Render.h"
#include <cmath>
#include "Logger.h"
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

// ---------------- DemoScene ----------------

DemoScene::DemoScene()
{
    m_far.v[0] = Vertex2f{
        Vec2f{ -300.0f, 200.0f },
        0.6f,
        Color{ 0, 0, 255, 255 }
    };

    m_far.v[1] = Vertex2f{
        Vec2f{ 250.0f, 200.0f },
        0.6f,
        Color{ 0, 0, 255, 255 }
    };

    m_far.v[2] = Vertex2f{
        Vec2f{ 0.0f, -250.0f },
        0.6f,
        Color{ 0, 0, 255, 255 }
    };

    m_near.v[0] = Vertex2f{
        Vec2f{ -180.0f, 120.0f },
        0.2f,
        Color{ 255, 0, 0, 255 }
    };

    m_near.v[1] = Vertex2f{
        Vec2f{ 180.0f, 120.0f },
        0.5f,
        Color{ 255, 0, 0, 255 }
    };

    m_near.v[2] = Vertex2f{
        Vec2f{ 0.0f, -180.0f },
        0.8f,
        Color{ 255, 0, 0, 255 }
    };

    m_physicsWorld.AddParticle(
        10.0f,
        1.0f,
        Vec2f{ 0.0f, 250.0f }
    );
}

void DemoScene::Update(float DeltaTime)
{
    m_physicsWorld.Update(DeltaTime);
}

void DemoScene::Draw(
    Renderer& renderer,
    float Alpha
) const
{
    if (!renderer.Ready()) return;

    renderer.DrawTriangle(
        m_far.v[0],
        m_far.v[1],
        m_far.v[2]
    );

    renderer.DrawTriangle(
        m_near.v[0],
        m_near.v[1],
        m_near.v[2]
    );

    for (
        size_t i = 0;
        i < m_physicsWorld.GetParticleCount();
        ++i
        )
    {
        const Particle2D* particle =
            m_physicsWorld.GetParticle(i);

        if (!particle) continue;

        const Vec2f renderPosition =
            particle->GetInterpolatedPosition(Alpha);


        Log(
            "Alpha: ", Alpha,
            " Previous: ", particle->previousPosition.y,
            " Current: ", particle->position.y,
            " Render: ", renderPosition.y
        );

        renderer.DrawDisc(
            renderPosition,
            particle->radius,
            0.1f,
            Color{ 255, 255, 0, 255 }
        );
    }
}