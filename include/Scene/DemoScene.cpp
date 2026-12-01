#include "DemoScene.h"
#include "Logger.h"
#include <random>
#include "Integrator/ForwardEuler.h"
#include "Integrator/BackwardEuler.h"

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