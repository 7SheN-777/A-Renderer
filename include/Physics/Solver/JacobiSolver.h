// JacobiSolver 迭代求解线性方程组，以相邻两轮解的最大变化判断收敛。

#pragma once

#include <vector>
#include <cmath>
#include <algorithm>
#include "Logger.h"

class JacobiSolver
{
public:

    static bool Solve(const std::vector<std::vector<float>>& A,const std::vector<float>& b,std::vector<float>& x,int MaxIterations = 1000,float Tolerance = 1e-5f)
    {
        const size_t N = b.size();

        // 检查矩阵维度
        if (A.size() != N || x.size() != N)
            return false;

        for (const auto& Row : A)
        {
            if (Row.size() != N)
                return false;
        }

        // 检查对角元素
        for (size_t i = 0; i < N; ++i)
        {
            if (std::abs(A[i][i]) < 1e-8f)
                return false;
        }

        std::vector<float> NextX(N);

        for (int Iteration = 0; Iteration < MaxIterations; ++Iteration)
        {
            // 计算下一轮的解
            for (size_t i = 0; i < N; ++i)
            {
                float Sum = 0.0f;

                for (size_t j = 0; j < N; ++j)
                {
                    if (i == j)
                        continue;

                    Sum += A[i][j] * x[j];
                }

                NextX[i] = (b[i] - Sum) / A[i][i];
            }

            // 计算本轮误差
            float Error = 0.0f;

            for (size_t i = 0; i < N; ++i)
            {
                Error = (std::max)(
                    Error,
                    std::abs(NextX[i] - x[i])
                );
            }

            // 更新解
            x = NextX;

            if (Error < Tolerance)
                return true;
        }

        return false;
    }
};