#pragma once

#include "World2D.h"
#include "World3D.h"
#include <memory>

enum class WorldKind { TwoD, ThreeD };

inline std::unique_ptr<IWorld> CreateWorld(WorldKind kind, FrameBuffer& target)
{
    if (kind == WorldKind::ThreeD)
        return std::make_unique<World3D>(target);

    return std::make_unique<World2D>(target);
}
