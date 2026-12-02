// Color 表示一个像素的 RGBA 通道；FrameBuffer 管理颜色与深度缓冲，提供清屏、深度测试和像素读写。

#pragma once
#ifndef UNICODE
#define UNICODE
#endif // !UNICODE
#include <vector>
#include <cstring>
#include <windows.h>

/* FrameBuffer仅作为数据容器存在 */

struct Color
{
	uint8_t r, g, b, a;
};

class FrameBuffer
{
private:
	int CurrentWindowWidth = 0;
	int CurrentWindowHeight = 0;
	std::vector<uint32_t> pixels;
	std::vector<float> depthPixels;
public:
	FrameBuffer() = default;
	FrameBuffer(int width, int height);

	//尺寸相关函数
	void Resize(int width, int height);//消息处理时调用改变缓冲区大小
	bool Empty() const;
	int GetWidth() const;
	int GetHeight() const;

	//像素相关函数
	void SetPixelRaw(int x, int y, uint32_t pixel);//未包装color直接原始数据设置像素
	void SetPixel(int x, int y, Color color);
	uint32_t GetPixelRaw(int x, int y) const;
	Color GetPixel(int x, int y) const;

	//包装函数，把uint8_t的Color与uint32_t的真实像素互相转换
	static std::uint32_t Pack(Color color)
	{
		return (std::uint32_t(color.a) << 24) |
			(std::uint32_t(color.r) << 16) |
			(std::uint32_t(color.g) << 8) |
			std::uint32_t(color.b);
	}
	static Color UnPack(uint32_t pixel) {
		return Color{
			uint8_t((pixel >> 16) & 0xFF),
			uint8_t((pixel >> 8) & 0xFF),
			uint8_t(pixel & 0xFF),
			uint8_t((pixel >> 24) & 0xFF)
		};
	};

	//批量像素更改
	uint32_t* Data() { return pixels.data(); }
	const uint32_t* Data() const { return pixels.data(); }

	//直接绘制整个画板
	void Clear(Color color);

	//深度缓冲区相关函数
	void ClearDepth();//重置深度缓冲区
	bool DepthTestAndSet(int x, int y, float depth);//深度测试并设置深度值
};

