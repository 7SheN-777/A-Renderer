// Camera3D 维护视点和投影参数，提供局部移动、转向及观察投影矩阵。
// Mesh3D 保存局部顶点和索引网格，内部 Triangle 记录三个顶点索引及面颜色。
// Renderer3D 负责顶点变换、视锥裁剪和屏幕映射，再把图元交给光栅器。

#pragma once

#include "Rasterizer.h"
#include <array>
#include <vector>

struct Camera3D
{
    Vec3f position{ 0, 0, 5 };
    Vec3f target{};
    float aspect = 1;
    float verticalFov = 1.04719755f;
    float nearPlane = 0.1f;
    float farPlane = 100;

    void Turn(float yawDelta, float pitchDelta);
    void MoveLocal(float rightDistance, float forwardDistance);
    Mat4x4 ViewProjection() const;
};

struct Mesh3D
{
    struct Triangle
    {
        std::array<size_t, 3> indices;
        Color color;
    };

    std::vector<Vec3f> positions;
    std::vector<Triangle> triangles;
    std::vector<Color> vertexColors; // Optional, one per position.
};

class Renderer3D
{
public:
    explicit Renderer3D(FrameBuffer& target) { m_rasterizer.Attach(&target); }
    void BeginBatch() { m_rasterizer.BeginBatch(); }
    void EndBatch() { m_rasterizer.EndBatch(); }

    void DrawOverlayLine(Vec4f clipA, Vec4f clipB, Color color);
    void DrawMesh(const Mesh3D& mesh, const Mat4x4& model, const Camera3D& camera);

private:
    Rasterizer m_rasterizer;
};
