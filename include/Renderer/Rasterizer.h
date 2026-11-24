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

	int GetWidth() const;
	int GetHeight() const;

	// 深度测试版直线：depth 与 color 都沿端点线性插值后再逐像素比较
	void DrawLine(const Vertex& v0, const Vertex& v1);

	// 便捷重载：两端深度与颜色相同
	void DrawLine(Vec2f a, Vec2f b, float depth, Color color);

	// 实心圆盘（质量点）：逐行扫描线填充，带深度测试
	// center 为浮点坐标，像素中心按 (x + 0.5, y + 0.5) 计算，边缘更整齐
	void DrawDisc(Vec2f center, float radius, float depth, Color color);

	// 三角形：重心插值深度与颜色
	void DrawTriangle(const Vertex& v0, const Vertex& v1, const Vertex& v2);

private:
	FrameBuffer* m_framebuffer = nullptr;
};
