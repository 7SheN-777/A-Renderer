#pragma once

#include "Physics/Collision/OBB.h"
#include "Renderer3D.h"

inline void DrawOBBOutline(Renderer3D& renderer, const OBB& box, const Mat4x4& viewProjection)
{
    const Vec3f x = box.axes[0] * box.halfExtents.x;
    const Vec3f y = box.axes[1] * box.halfExtents.y;
    const Vec3f z = box.axes[2] * box.halfExtents.z;
    std::array<Vec4f, 8> corners;
    for (unsigned i = 0; i < corners.size(); ++i)
    {
        const Vec3f p = box.center + x * ((i & 1) ? 1.f : -1.f)
                                   + y * ((i & 2) ? 1.f : -1.f)
                                   + z * ((i & 4) ? 1.f : -1.f);
        corners[i] = Multiply(viewProjection, Vec4f{p.x, p.y, p.z, 1});
    }
    constexpr Color highlight{160, 255, 48, 255};
    // Adjacent corners differ by one sign. Submit each edge once.
    for (unsigned i = 0; i < corners.size(); ++i)
        for (unsigned bit : {1u, 2u, 4u})
            if (!(i & bit))
                renderer.DrawOverlayLine(corners[i], corners[i | bit], highlight);
}
