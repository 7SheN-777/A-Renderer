#pragma once

#include "CoreMath.h"
#include <vector>

struct ParticleState
{
    Vec2f Position{ 0.0f, 0.0f };
    Vec2f Velocity{ 0.0f, 0.0f };
    Vec2f Acceleration{ 0.0f, 0.0f };
};

using ParticleStates = std::vector<ParticleState>;