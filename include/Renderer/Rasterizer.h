#pragma once
#include "FrameBuffer.h"
#include "CoreMath.h"
#include "Vertex.h"
class Rasterizer
{
	//线段绘制函数，使用Bresenham算法
	
};

void DrawLine(FrameBuffer& framebuffer, Vertex v0, Vertex v1);

void DrawTriangle(FrameBuffer& framebuffer, Vertex v0, Vertex v1, Vertex v2);