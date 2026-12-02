// World3D 协调三维场景、摄像机和渲染批次，处理视角输入、投影宽高比及包围盒显示开关。

#pragma once

#include "IWorld.h"
#include "Scene/Scene3D.h"

class World3D final : public IWorld
{
public:
    explicit World3D(FrameBuffer& target, const std::filesystem::path& sceneFile = L"scenes/boxes.json");
    void Update(float deltaTime) override;
    void OnResize(int width, int height) override;
    void OnMouseLook(int dx, int dy) override;
    void OnKeyPressed(unsigned int key) override;
    void Render() override;

private:
    FrameBuffer& m_target;
    Renderer3D m_renderer;
    Camera3D m_camera;
    Scene3D m_scene;
    bool m_showBounds = false;
};
