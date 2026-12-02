// OBB 用中心、三条世界空间朝向轴和半尺寸描述有向包围盒，供碰撞检测和调试线框共用。

#pragma once
#include "CoreMath.h"
#include <array>

struct OBB
{
    Vec3f center;
    std::array<Vec3f, 3> axes; // Orthonormal world-space directions.
    Vec3f halfExtents;

    static OBB FromPose(Vec3f center, const Mat4x4& rotation, Vec3f halfExtents)
    {
        const auto& r = rotation.rows;
        return {center, {{{r[0][0], r[1][0], r[2][0]},
                          {r[0][1], r[1][1], r[2][1]},
                          {r[0][2], r[1][2], r[2][2]}}}, halfExtents};
    }
};
