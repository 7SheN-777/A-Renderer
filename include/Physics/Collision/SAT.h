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
