// World2D 将二维场景和渲染器接入主循环，传入世界边界，并使用物理插值系数绘制场景。

#pragma once

#include "IWorld.h"
#include "Scene/DemoScene.h"

class World2D final : public IWorld
{
public:
    explicit World2D(FrameBuffer& target)
    {
        m_renderer.Attach(&target);
    }

    void Update(float deltaTime) override
    {
        m_scene.Update(deltaTime, m_renderer.GetWorldBounds());
    }

    void Render() override
    {
        m_renderer.BeginFrame({ 30, 30, 30, 255 });
        m_renderer.BeginBatch();
        m_scene.Draw(m_renderer, m_scene.GetInterpolationAlpha());
        m_renderer.EndBatch();
    }

    void OnResize(int, int) override
    {
        // Camera2D reads the current framebuffer dimensions at draw time.
    }

private:
    Renderer m_renderer;
    DemoScene m_scene;
};
