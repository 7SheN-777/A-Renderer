#pragma once

#include "Physics/Collision/OBB.h"

inline Vec3f ApplyTensor(const OBB& pose, Vec3f diagonal, Vec3f vector)
{
    return pose.axes[0] * (diagonal.x * Dot(pose.axes[0], vector))
         + pose.axes[1] * (diagonal.y * Dot(pose.axes[1], vector))
         + pose.axes[2] * (diagonal.z * Dot(pose.axes[2], vector));
}
