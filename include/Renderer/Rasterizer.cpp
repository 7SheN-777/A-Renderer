#include "Rasterizer.h"

void DrawLine(FrameBuffer& framebuffer, Vertex v0,Vertex v1)
{
	int x0 = v0.position.x, y0 = v0.position.y;
	int x1 = v1.position.x, y1 = v1.position.y;

	int dx = std::abs(x1 - x0);
	int dy = std::abs(y1 - y0);

	int sx = (x0 < x1) ? 1 : -1;
	int sy = (y0 < y1) ? 1 : -1;

	int err = dx - dy;

	while (true)
	{
		Color color;
		color.r = v0.color.r;
		color.g = v0.color.g;
		color.b = v0.color.b;
		color.a = v0.color.a;
		framebuffer.SetPixel(x0, y0, color);

		if (x0 == x1 && y0 == y1)
			break;

		int err2 = err * 2;

		if (err2 > -dy) {
			err -= dy;
			x0 += sx;
		}
		if (err2 < dx) {
			err += dx;
			y0 += sy;
		}
	}
}

static int EdgeFunction(Vec2i a, Vec2i b, Vec2i c)
{
	return Cross(Vec2i{ b.x - a.x, b.y - a.y }, Vec2i{ c.x - a.x, c.y - a.y });
}



void DrawTriangle(FrameBuffer& framebuffer, Vertex v0, Vertex v1, Vertex v2)
{
	int area = EdgeFunction(v0.position, v1.position, v2.position);
	if (area == 0) return;

	int minX = Min3(v0.position.x, v1.position.x, v2.position.x);
	int maxX = Max3(v0.position.x, v1.position.x, v2.position.x);
	int minY = Min3(v0.position.y, v1.position.y, v2.position.y);
	int maxY = Max3(v0.position.y, v1.position.y, v2.position.y);

	minX = Clamp(minX, 0, framebuffer.GetWidth() - 1);
	maxX = Clamp(maxX, 0, framebuffer.GetWidth() - 1);
	minY = Clamp(minY, 0, framebuffer.GetHeight() - 1);
	maxY = Clamp(maxY, 0, framebuffer.GetHeight() - 1);

	bool ccw = area > 0;

	for (int Y = minY; Y <= maxY; ++Y)
	{
		for (int X = minX; X <= maxX; ++X)
		{
			Vec2i p{ X,Y };

			float w0 = (float)EdgeFunction(v1.position, v2.position, p) / area;
			float w1 = (float)EdgeFunction(v2.position, v0.position, p) / area;
			float w2 = (float)EdgeFunction(v0.position, v1.position, p) / area;

			bool inside = ccw ? (w0 >= 0 && w1 >= 0 && w2 >= 0) : (w0 <= 0 && w1 <= 0 && w2 <= 0);
			
			if (inside)
			{
				bool depthTest = framebuffer.DepthTestAndSet(X, Y, w0 * v0.depth + w1 * v1.depth + w2 * v2.depth);
				if (depthTest)
				{
					Color color;
					color.r = w0 * v0.color.r + w1 * v1.color.r + w2 * v2.color.r;
					color.g = w0 * v0.color.g + w1 * v1.color.g + w2 * v2.color.g;
					color.b = w0 * v0.color.b + w1 * v1.color.b + w2 * v2.color.b;
					framebuffer.SetPixel(X, Y, color);
				}
			}
		}
	}
}
