#pragma once

#include "Rasterizer.h"
#include "CoreMath.h"
#include "Vertex.h"
#include "PhysicsWorld.h"

// 2D 相机
struct Camera2D
{
    Vec2f center{ 0.0f, 0.0f };
    float zoom = 1.0f;
    bool yUp = true;

    Vec2f WorldToScreen(
        Vec2f world,
        int screenWidth,
        int screenHeight
    ) const;
};

// 渲染器
class Renderer
{
public:
    void Attach(FrameBuffer* framebuffer)
    {
        m_rasterizer.Attach(framebuffer);
    }

    bool Ready() const
    {
        return m_rasterizer.Ready();
    }

    Camera2D& GetCamera()
    {
        return m_camera;
    }

    const Camera2D& GetCamera() const
    {
        return m_camera;
    }

    void SetCamera(const Camera2D& camera)
    {
        m_camera = camera;
    }

    int GetWidth() const
    {
        return m_rasterizer.GetWidth();
    }

    int GetHeight() const
    {
        return m_rasterizer.GetHeight();
    }

    Vec2f WorldToScreen(Vec2f world) const
    {
        return m_camera.WorldToScreen(
            world,
            GetWidth(),
            GetHeight()
        );
    }

    void BeginBatch() { m_rasterizer.BeginBatch(); }
    void EndBatch() { m_rasterizer.EndBatch(); }

    void BeginFrame(Color clearColor);

    void DrawLine(const Vertex2f& v0, const Vertex2f& v1);

    void DrawLine(
        Vec2f a,
        Vec2f b,
        float depth,
        Color color
    );

    void DrawDisc(
        Vec2f center,
        float radius,
        float depth,
        Color color
    );

    void DrawTriangle(
        const Vertex2f& v0,
        const Vertex2f& v1,
        const Vertex2f& v2
    );

    Rect2f GetWorldBounds() const;

private:
    Vertex ToScreen(const Vertex2f& v) const;

    Rasterizer m_rasterizer;
    Camera2D m_camera;
};

// 场景基类
class Scene
{
public:
    virtual ~Scene() = default;

    virtual void Update(float DeltaTime) = 0;

    virtual void Update(float DeltaTime, const Rect2f& WorldBounds)
    {
        Update(DeltaTime);
    }

    virtual void Draw(
        Renderer& renderer,
        float Alpha
    ) const = 0;

    virtual float GetInterpolationAlpha() const = 0;
};

// 演示场景
class DemoScene : public Scene
{
public:
    DemoScene();

    void Update(float DeltaTime) override;
    void Update(float DeltaTime, const Rect2f& WorldBounds) override;

    void Draw(
        Renderer& renderer,
        float Alpha
    ) const override;

    float GetInterpolationAlpha() const override
    {
        return m_physicsWorld.GetInterpolationAlpha();
    }
private:
    struct Triangle
    {
        Vertex2f v[3];
    };

    Triangle m_far;
    Triangle m_near;

    PhysicsWorld m_physicsWorld;

    Rect2f m_worldBounds{};
};