#pragma once

#include "Rasterizer.h"
#include "CoreMath.h"
#include "Vertex.h"
#include "PhysicsWorld.h"

// 2D 相机：负责世界坐标 -> 屏幕坐标
// 默认 center = (0,0)、zoom = 1、yUp = true，即世界原点在屏幕中心、Y 轴向上
struct Camera2D
{
	Vec2f center{ 0.0f, 0.0f };
	float zoom = 1.0f;
	bool yUp = true;

	Vec2f WorldToScreen(Vec2f world, int screenWidth, int screenHeight) const;
};

// 渲染器：把画布、相机和光栅化器封装成一个对象
// 所有图元接口接收世界坐标（Vertex2f / Vec2f），投影在内部完成
class Renderer
{
public:
	void Attach(FrameBuffer* framebuffer) { m_rasterizer.Attach(framebuffer); }
	bool Ready() const { return m_rasterizer.Ready(); }

	Camera2D& GetCamera() { return m_camera; }
	const Camera2D& GetCamera() const { return m_camera; }
	void SetCamera(const Camera2D& camera) { m_camera = camera; }

	int GetWidth() const { return m_rasterizer.GetWidth(); }
	int GetHeight() const { return m_rasterizer.GetHeight(); }

	Vec2f WorldToScreen(Vec2f world) const
	{
		return m_camera.WorldToScreen(world, GetWidth(), GetHeight());
	}

	// 每帧开始：清颜色并清深度
	void BeginFrame(Color clearColor);

	// ---------------- 图元（世界坐标） ----------------
	void DrawLine(const Vertex2f& v0, const Vertex2f& v1);
	void DrawLine(Vec2f a, Vec2f b, float depth, Color color);
	void DrawDisc(Vec2f center, float radius, float depth, Color color);
	void DrawTriangle(const Vertex2f& v0, const Vertex2f& v1, const Vertex2f& v2);

private:
	Vertex ToScreen(const Vertex2f& v) const;

	Rasterizer m_rasterizer;
	Camera2D m_camera;
};

// 场景基类：用类来存几何与每帧状态，渲染交给 Renderer
class Scene
{
public:
	virtual ~Scene() = default;

	// deltaTime 为距上一帧的秒数
	virtual void Update(float deltaTime) = 0;

	// 调用时 Renderer 已完成 BeginFrame
	virtual void Draw(Renderer& renderer) const = 0;
};

// 演示场景：把原来 Render() 里散落的硬编码几何搬进成员变量
class DemoScene : public Scene
{
public:
	DemoScene();

	void Update(float deltaTime) override;
	void Draw(Renderer& renderer) const override;

private:
	struct Triangle
	{
		Vertex2f v[3];
	};

	Triangle m_far;
	Triangle m_near;

	PhysicsWorld m_physicsWorld;

	static constexpr float FixedDeltaTime = 1.0f / 60.0f;
	float m_physicsAccumulator = 0.0f;
};
