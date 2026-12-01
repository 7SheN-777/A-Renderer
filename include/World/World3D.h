#pragma once

#include "IWorld.h"
#include "Renderer3D.h"

class World3D final : public IWorld
{
public:
    explicit World3D(FrameBuffer& target);
    void Update(float deltaTime) override;
    void OnResize(int width, int height) override;
    void Render() override;

private:
    FrameBuffer& m_target;
    Renderer3D m_renderer;
    Camera3D m_camera;
    Mesh3D m_cube;
    float m_angle = 0;
    float m_orbit = 0.55f;
    float m_distance = 5.0f;
};
