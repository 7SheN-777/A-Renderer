// Rasterizer 将屏幕空间的线段、圆盘和三角形写入帧缓冲，可按水平分带并行绘制。
// Primitive 标识图元类型，Command 保存批处理所需的绘制参数，LineMode 控制线段的深度测试或叠加显示。

#pragma once
#include "FrameBuffer.h"
#include "CoreMath.h"
#include "Vertex.h"

// 底层光栅化器：只处理屏幕空间的像素写入与深度测试
// 持有 FrameBuffer 指针后，调用方不必再把画布一路往函数参数里传
class Rasterizer
{
public:
	void Attach(FrameBuffer* framebuffer) { m_framebuffer = framebuffer; }
	FrameBuffer* GetFrameBuffer() const { return m_framebuffer; }
	bool Ready() const { return m_framebuffer != nullptr && !m_framebuffer->Empty(); }

	void BeginBatch();
	void EndBatch();

	int GetWidth() const;
	int GetHeight() const;

	// 深度测试版直线：depth 与 color 都沿端点线性插值后再逐像素比较
	enum class LineMode { DepthTest, Overlay };
	void DrawLine(const Vertex& v0, const Vertex& v1, LineMode mode = LineMode::DepthTest);

	// 便捷重载：两端深度与颜色相同
	void DrawLine(Vec2f a, Vec2f b, float depth, Color color);

	// 实心圆盘（质量点）：逐行扫描线填充，带深度测试
	// center 为浮点坐标，像素中心按 (x + 0.5, y + 0.5) 计算，边缘更整齐
	void DrawDisc(Vec2f center, float radius, float depth, Color color);

	// 三角形：重心插值深度与颜色
	void DrawTriangle(const Vertex& v0, const Vertex& v1, const Vertex& v2);

private:
	enum class Primitive { Line, Disc, Triangle };
	struct Command
	{
		Primitive type;
		Vertex a{}, b{}, c{};
		Vec2f center{};
		float radius{};
		LineMode lineMode = LineMode::DepthTest;
	};

	void Queue(const Command& command, int minY, int maxY);
	void DrawRows(const Command& command, int first, int last);
	void LineRows(const Vertex& a, const Vertex& b, int first, int last, LineMode mode);
	void DiscRows(Vec2f center, float radius, float depth, Color color, int first, int last);
	void TriangleRows(const Vertex& a, const Vertex& b, const Vertex& c, int first, int last);

	static constexpr int bandHeight = 16;
	bool m_batching = false;
	std::vector<Command> m_commands;
	std::vector<std::vector<size_t>> m_bands;
	FrameBuffer* m_framebuffer = nullptr;
};
