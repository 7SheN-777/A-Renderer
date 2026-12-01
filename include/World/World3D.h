#pragma once

#include "IWorld.h"
#include "Scene/Scene3D.h"

class World3D final : public IWorld
{
public:
    explicit World3D(FrameBuffer& target);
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
