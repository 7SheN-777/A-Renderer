#include "Render.h"

#include <cmath>

// ---------------- Camera2D ----------------

Vec2f Camera2D::WorldToScreen(Vec2f world, int screenWidth, int screenHeight) const
{
	const float dx = (world.x - center.x) * zoom;
	const float dy = (world.y - center.y) * zoom;

	return Vec2f{
		float(screenWidth) * 0.5f + dx,
		float(screenHeight) * 0.5f + (yUp ? -dy : dy)
	};
}

// ---------------- Renderer ----------------

void Renderer::BeginFrame(Color clearColor)
{
	if (!Ready()) return;

	FrameBuffer* fb = m_rasterizer.GetFrameBuffer();
	fb->Clear(clearColor);
	fb->ClearDepth();
}

Vertex Renderer::ToScreen(const Vertex2f& v) const
{
	const Vec2f s = WorldToScreen(v.position);

	Vertex out;
	out.position = Vec2i{ int(roundf(s.x)), int(roundf(s.y)) };
	out.depth = v.depth;
	out.color = v.color;
	return out;
}

void Renderer::DrawLine(const Vertex2f& v0, const Vertex2f& v1)
{
	if (!Ready()) return;
	m_rasterizer.DrawLine(ToScreen(v0), ToScreen(v1));
}

void Renderer::DrawLine(Vec2f a, Vec2f b, float depth, Color color)
{
	const Vertex2f v0{ a, depth, color };
	const Vertex2f v1{ b, depth, color };
	DrawLine(v0, v1);
}

void Renderer::DrawDisc(Vec2f centerWorld, float radius, float depth, Color color)
{
	if (!Ready()) return;

	// 半径同样要跟着相机缩放，否则拉远后点会显得过大
	const Vec2f c = WorldToScreen(centerWorld);
	m_rasterizer.DrawDisc(c, radius * m_camera.zoom, depth, color);
}

void Renderer::DrawTriangle(const Vertex2f& v0, const Vertex2f& v1, const Vertex2f& v2)
{
	if (!Ready()) return;
	m_rasterizer.DrawTriangle(ToScreen(v0), ToScreen(v1), ToScreen(v2));
}

// ---------------- DemoScene ----------------

DemoScene::DemoScene():
	test(8, 1.0f, Vec2f{ -100.0f, 150.0f }, Vec2f{ 0.0f, 0.0f }, Vec2f{ 0.0f, -9.8f })
{
	// 世界坐标：原点在屏幕中心，Y 轴向上
	m_far.v[0] = Vertex2f{ Vec2f{ -300.0f,  200.0f }, 0.6f, Color{ 0, 0, 255, 255 } };
	m_far.v[1] = Vertex2f{ Vec2f{  250.0f,  200.0f }, 0.6f, Color{ 0, 0, 255, 255 } };
	m_far.v[2] = Vertex2f{ Vec2f{    0.0f, -250.0f }, 0.6f, Color{ 0, 0, 255, 255 } };

	m_near.v[0] = Vertex2f{ Vec2f{ -180.0f,  120.0f }, 0.2f, Color{ 255, 0, 0, 255 } };
	m_near.v[1] = Vertex2f{ Vec2f{  180.0f,  120.0f }, 0.5f, Color{ 255, 0, 0, 255 } };
	m_near.v[2] = Vertex2f{ Vec2f{    0.0f, -180.0f }, 0.8f, Color{ 255, 0, 0, 255 } };
}

void DemoScene::Update(float deltaTime)
{
	// 预留：后续在这里推进物理积分
	test.Update(deltaTime);
}

void DemoScene::Draw(Renderer& renderer) const
{
	if (!renderer.Ready()) return;

	// 两个三角形：验证重心插值深度与深度测试
	renderer.DrawTriangle(m_far.v[0], m_far.v[1], m_far.v[2]);
	renderer.DrawTriangle(m_near.v[0], m_near.v[1], m_near.v[2]);

	renderer.DrawDisc(test.position, float(test.radius), 0.05f,
		Color{ 255, 170, 60, 255 });
}
