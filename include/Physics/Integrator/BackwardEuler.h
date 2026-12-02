// BackwardEuler 根据粒子质量、外力和弹簧刚度组装线性方程，调用 JacobiSolver 求出下一步的位置并更新速度。


#pragma once

#include "Integrator.h"
#include "Solver/JacobiSolver.h"

#include <vector>
#include <cmath>
#include <unordered_map>

class BackwardEuler : public Integrator
{
public:

    void Integrate(
        PhysicsState& State,
        float DeltaTime,
        const ForceFunction& CalculateForce) override
    {
        if (DeltaTime <= 0.0f || State.Particles.empty())
            return;

        const size_t ParticleCount = State.Particles.size();
        const size_t DofCount = ParticleCount * 2;

        const float DtSquared = DeltaTime * DeltaTime;

        // 先计算当前时刻的力
        CalculateForce(State);

        // 建立粒子指针到状态索引的映射
        std::unordered_map<Particle2D*, size_t> ParticleIndices;

        for (size_t i = 0; i < ParticleCount; ++i)
        {
            ParticleIndices[State.Particles[i].Particle] = i;
        }

        // 初始化全局矩阵和向量
        std::vector<std::vector<float>> A(
            DofCount,
            std::vector<float>(DofCount, 0.0f)
        );

        std::vector<float> B(DofCount, 0.0f);
        std::vector<float> X(DofCount, 0.0f);

        // 初始化每个粒子的方程
        for (size_t i = 0; i < ParticleCount; ++i)
        {
            const ParticleState& P = State.Particles[i];

            const size_t IX = i * 2;
            const size_t IY = IX + 1;

            // 静态粒子：位置保持不变
            if (P.Particle->bIsStatic)
            {
                A[IX][IX] = 1.0f;
                A[IY][IY] = 1.0f;

                B[IX] = P.position.x;
                B[IY] = P.position.y;

                X[IX] = P.position.x;
                X[IY] = P.position.y;

                continue;
            }

            const float InvMass = 1.0f / P.Particle->mass;
            const float Scale = DtSquared * InvMass;

            // 单位矩阵
            A[IX][IX] = 1.0f;
            A[IY][IY] = 1.0f;

            // 当前力作为初始线性化力
            B[IX] = P.position.x
                + DeltaTime * P.velocity.x
                + Scale * P.force.x;

            B[IY] = P.position.y
                + DeltaTime * P.velocity.y
                + Scale * P.force.y;

            // 初始猜测：显式位置预测
            X[IX] = P.position.x + DeltaTime * P.velocity.x;
            X[IY] = P.position.y + DeltaTime * P.velocity.y;
        }

        // 遍历所有弹簧，组装全局刚度矩阵
        for (const SpringState& Spring : State.Springs)
        {
            auto ItA = ParticleIndices.find(Spring.ParticleA);
            auto ItB = ParticleIndices.find(Spring.ParticleB);

            if (ItA == ParticleIndices.end() ||
                ItB == ParticleIndices.end())
            {
                continue;
            }

            const size_t IndexA = ItA->second;
            const size_t IndexB = ItB->second;

            const ParticleState& PA = State.Particles[IndexA];
            const ParticleState& PB = State.Particles[IndexB];

            const Vec2f Delta = PB.position - PA.position;
            const float Length = std::sqrt(
                Delta.x * Delta.x + Delta.y * Delta.y
            );

            if (Length <= 1e-6f)
                continue;

            const Vec2f Direction = Delta / Length;

            const float Ratio = Spring.RestLength / Length;
            const float K = Spring.Stiffness;

            // 二维弹簧刚度矩阵
            const float Kxx =
                K * (1.0f - Ratio * Direction.y * Direction.y);

            const float Kxy =
                K * Ratio * Direction.x * Direction.y;

            const float Kyy =
                K * (1.0f - Ratio * Direction.x * Direction.x);

            const size_t AX = IndexA * 2;
            const size_t AY = AX + 1;

            const size_t BX = IndexB * 2;
            const size_t BY = BX + 1;

            // 相对位置
            const float DX = Delta.x;
            const float DY = Delta.y;

            // A 端的矩阵系数
            if (!PA.Particle->bIsStatic)
            {
                const float ScaleA =
                    DtSquared / PA.Particle->mass;

                A[AX][AX] += ScaleA * Kxx;
                A[AX][AY] += ScaleA * Kxy;
                A[AX][BX] -= ScaleA * Kxx;
                A[AX][BY] -= ScaleA * Kxy;

                A[AY][AX] += ScaleA * Kxy;
                A[AY][AY] += ScaleA * Kyy;
                A[AY][BX] -= ScaleA * Kxy;
                A[AY][BY] -= ScaleA * Kyy;

                // 修正线性化右侧向量
                B[AX] -= ScaleA * (Kxx * DX + Kxy * DY);
                B[AY] -= ScaleA * (Kxy * DX + Kyy * DY);
            }

            // B 端的矩阵系数
            if (!PB.Particle->bIsStatic)
            {
                const float ScaleB =
                    DtSquared / PB.Particle->mass;

                A[BX][AX] -= ScaleB * Kxx;
                A[BX][AY] -= ScaleB * Kxy;
                A[BX][BX] += ScaleB * Kxx;
                A[BX][BY] += ScaleB * Kxy;

                A[BY][AX] -= ScaleB * Kxy;
                A[BY][AY] -= ScaleB * Kyy;
                A[BY][BX] += ScaleB * Kxy;
                A[BY][BY] += ScaleB * Kyy;

                // 修正线性化右侧向量
                B[BX] += ScaleB * (Kxx * DX + Kxy * DY);
                B[BY] += ScaleB * (Kxy * DX + Kyy * DY);
            }
        }

        // 使用 Jacobi 求解下一时刻的位置
        const bool bConverged = JacobiSolver::Solve(
            A,
            B,
            X,
            1000,
            1e-5f
        );

        if (!bConverged)
            return;

        // 更新粒子位置和速度
        for (size_t i = 0; i < ParticleCount; ++i)
        {
            ParticleState& P = State.Particles[i];

            if (P.Particle->bIsStatic)
                continue;

            const size_t IX = i * 2;
            const size_t IY = IX + 1;

            const Vec2f OldPosition = P.position;
            const Vec2f OldVelocity = P.velocity;

            P.position = Vec2f{ X[IX], X[IY] };

            P.velocity =
                (P.position - OldPosition) / DeltaTime;

            P.acceleration =
                (P.velocity - OldVelocity) / DeltaTime;
        }

        // 重新计算新状态下的力和加速度
        CalculateForce(State);
    }
};