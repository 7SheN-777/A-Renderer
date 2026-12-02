// Vertex2f 保存二维世界坐标、深度和颜色；投影后的 Vertex 保存光栅器使用的像素坐标、深度和颜色。

#pragma once
#include "CoreMath.h"
#include "FrameBuffer.h"

// 屏幕空间顶点：position 为整数像素坐标，供光栅化器直接使用
struct Vertex
{
	Vec2i position;
	float depth;
	Color color;   
};

// 世界空间顶点：position 为浮点坐标，由 Renderer 投影到屏幕后再交给光栅化器
struct Vertex2f
{
	Vec2f position;
	float depth;
	Color color;
};
