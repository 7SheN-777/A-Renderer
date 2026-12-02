// WorldKind 表示启动时选定的世界类型，CreateWorld 据此构造实现 IWorld 的二维或三维世界。

#pragma once

#include "World2D.h"
#include "World3D.h"
#include <memory>

enum class WorldKind { TwoD, ThreeD };

inline std::unique_ptr<IWorld> CreateWorld(WorldKind kind, FrameBuffer& target, const std::filesystem::path& sceneFile = L"scenes/boxes.json")
{
    if (kind == WorldKind::ThreeD)
        return std::make_unique<World3D>(target, sceneFile);

    return std::make_unique<World2D>(target);
}
