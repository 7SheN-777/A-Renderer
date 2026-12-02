// Scene3D 创建并持有三维演示场景的物体，将刚体注册到物理世界，负责场景更新、网格绘制和可选的包围盒绘制。

#pragma once

#include "Objects/SceneObject3D.h"
#include <filesystem>
#include <memory>
#include "Physics/Dynamics/PhysicsWorld3D.h"

class Scene3D
{
public:
    explicit Scene3D(const std::filesystem::path& sceneFile = L"scenes/boxes.json");
    void Update(float deltaTime);
    void Draw(Renderer3D& renderer, const Camera3D& camera) const;

    void DrawBounds(Renderer3D& renderer, const Camera3D& camera) const;

private:
    std::vector<std::unique_ptr<SceneObject3D>> m_objects;
    PhysicsWorld3D m_physics;
};
