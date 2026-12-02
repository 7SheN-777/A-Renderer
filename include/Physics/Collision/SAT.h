// OBBContact 保存 SAT 检测得到的法线、穿透深度和世界空间接触点，供刚体求解器使用。

#pragma once
#include "OBB.h"
#include <optional>
#include <vector>

struct OBBContact
{
    Vec3f normal; // From A toward B.
    float penetration;
    std::vector<Vec3f> points; // World-space contact manifold.
};

std::optional<OBBContact> FindOBBContact(const OBB& a, const OBB& b);
