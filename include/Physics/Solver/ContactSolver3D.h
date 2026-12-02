// ContactSolver3D 为已注册刚体建立接触约束，迭代计算法向与摩擦冲量，并修正穿透。

#pragma once

#include <vector>

class SceneObject3D;

class ContactSolver3D
{
public:
    static void Solve(const std::vector<SceneObject3D*>& objects);
};
