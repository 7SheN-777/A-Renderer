#pragma once
#include "Rasterizer.h"
#include "Logger.h"
void Render(FrameBuffer& fb, float time)
{
	if (fb.Empty()) return;

    const int W = fb.GetWidth();
    const int H = fb.GetHeight();
    
    Vec2i s{ 0,0 };
    Vec2i e{ W-1, H-1 };
    
    int cx = W / 2;
    int cy = H / 2;
    int R = (W < H ? W : H) / 3;

    Vec2i v0, v1, v2;
    for (int i = 0; i < 3; ++i) {
        float ang = time + i * 2.0944f;   // 2π/3
        int x = cx + int(R * cosf(ang));
        int y = cy + int(R * sinf(ang));
        if (i == 0) v0 = { x, y };
        if (i == 1) v1 = { x, y };
        if (i == 2) v2 = { x, y };
    }

    // 远处的蓝色三角形：depth = 0.8f
    Vertex farA{
    {100, 100},
    0.6f,
    {0, 0, 255, 255}
    };

    Vertex farB{
        {650, 100},
        0.6f,
        {0, 0, 255, 255}
    };

    Vertex farC{
        {400, 550},
        0.6f,
        {0, 0, 255, 255}
    };


    Vertex nearA{
    {220, 180},
    0.2f,
    {255, 0, 0, 255}
    };

    Vertex nearB{
        {580, 180},
        0.5f,
        {255, 0, 0, 255}
    };

    Vertex nearC{
        {400, 480},
        0.8f,
        {255, 0, 0, 255}
    };

    fb.Clear({ 30, 30, 30, 255 });
    fb.ClearDepth();
    
    DrawTriangle(fb, nearA, nearB, nearC);
    DrawTriangle(fb, farA, farB, farC);

    constexpr float PI = 3.14159265358979323846f;

    Mat4x4 S = Scale(Vec3f{ 2.0f, 2.0f, 2.0f });
    Mat4x4 Ro = RotationZ(PI / 2.0f);
    Mat4x4 T = Translation(Vec3f{ 3.0f, 4.0f, 5.0f });
    Mat4x4 world = Multiply(
        Multiply(T, Ro),
        S
    );

    Vec4f local{
    1.0f,
    0.0f,
    0.0f,
    1.0f
    };

    Vec4f worldPos = Multiply(world, local);
	Log("World Position: (", worldPos.x, ", ", worldPos.y, ", ", worldPos.z, ", ", worldPos.w, ")");
}

class Renderer
{
public:
    void RenderTest(FrameBuffer& fb, float time)
    {
        if (fb.Empty()) return;

        const int W = fb.GetWidth();
        const int H = fb.GetHeight();

        fb.Clear(Color{ 0,0,0,255 });

        Vec2i s{ 0,0 };
        Vec2i e{ W - 1, H - 1 };

        int cx = W / 2;
        int cy = H / 2;
        int R = (W < H ? W : H) / 3;

        Vec2i v0, v1, v2;
        for (int i = 0; i < 3; ++i) {
            float ang = time + i * 2.0944f;   // 2π/3
            int x = cx + int(R * cosf(ang));
            int y = cy + int(R * sinf(ang));
            if (i == 0) v0 = { x, y };
            if (i == 1) v1 = { x, y };
            if (i == 2) v2 = { x, y };
        }

    }
};