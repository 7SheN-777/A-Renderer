// Scene 定义二维场景的更新、绘制和插值接口；DemoScene 创建粒子与弹簧并驱动物理演示。
// 内部 Triangle 保存三个用于二维绘制的世界空间顶点。

#pragma once

#include "Render.h"
#include "PhysicsWorld.h"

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