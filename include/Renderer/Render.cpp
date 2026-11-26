#include "Render.h"
#include <cmath>
#include "Logger.h"
#include <random>
#include "Integrator/ForwardEuler.h"
#include "Integrator/BackwardEuler.h"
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
// ---------------- DemoScene ----------------

DemoScene::DemoScene()
{
    m_physicsWorld.Clear();

    m_physicsWorld.SetGravity(
        Vec2f{ 0.0f, -980.0f }
    );

    constexpr int Rows = 5;
    constexpr int Cols = 5;

    constexpr float SpacingX = 80.0f;
    constexpr float SpacingY = 70.0f;

    Particle2D* Grid[Rows][Cols]{};

    // 1. 创建粒子
    for (int Row = 0; Row < Rows; ++Row)
    {
        for (int Col = 0; Col < Cols; ++Col)
        {
            const Vec2f Position{
                -160.0f + Col * SpacingX,
                250.0f - Row * SpacingY
            };

            // 最上面一排固定
            //const bool IsStatic = (Row == 0);

            Grid[Row][Col] = m_physicsWorld.AddParticle(
                8.0f,
                1.0f,
                Position,
                Vec2f{ 0.0f, 0.0f },
                false
            );
        }
    }

    // 2. 水平、竖直结构弹簧
    for (int Row = 0; Row < Rows; ++Row)
    {
        for (int Col = 0; Col < Cols; ++Col)
        {
            if (Col + 1 < Cols)
            {
                m_physicsWorld.AddSpring(
                    Grid[Row][Col],
                    Grid[Row][Col + 1],
                    1000.0f,
                    4.0f
                );
            }

            if (Row + 1 < Rows)
            {
                m_physicsWorld.AddSpring(
                    Grid[Row][Col],
                    Grid[Row + 1][Col],
                    1000.0f,
                    4.0f
                );
            }
        }
    }

    // 3. 对角线剪切弹簧
    for (int Row = 0; Row < Rows - 1; ++Row)
    {
        for (int Col = 0; Col < Cols - 1; ++Col)
        {
            // 左上到右下
            m_physicsWorld.AddSpring(
                Grid[Row][Col],
                Grid[Row + 1][Col + 1],
                1000.0f,
                3.0f
            );

            // 右上到左下
            m_physicsWorld.AddSpring(
                Grid[Row][Col + 1],
                Grid[Row + 1][Col],
                1000.0f,
                3.0f
            );
        }
    }
}

void DemoScene::Update(float DeltaTime)
{
    m_physicsWorld.Update(DeltaTime);
}

void DemoScene::Update(float DeltaTime, const Rect2f& WorldBounds)
{
    m_physicsWorld.SetBounds(WorldBounds);
    Update(DeltaTime);
}

void DemoScene::Draw(
    Renderer& renderer,
    float Alpha
) const
{
    if (!renderer.Ready()) return;

    // 绘制弹簧连接线
    for (size_t i = 0; i < m_physicsWorld.GetSpringCount(); ++i)
    {
        const Spring* Spring = m_physicsWorld.GetSpring(i);

        if (!Spring || !Spring->ParticleA || !Spring->ParticleB)
            continue;

        Vec2f A = Spring->ParticleA->GetInterpolatedPosition(Alpha);
        Vec2f B = Spring->ParticleB->GetInterpolatedPosition(Alpha);

        renderer.DrawLine(A, B, 0.1f,Color{ 255, 255, 255, 255 });
    }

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

        renderer.DrawDisc(
            renderPosition,
            particle->radius,
            0.1f,
            Color{ 255, 255, 0, 255 }
        );
    }
}