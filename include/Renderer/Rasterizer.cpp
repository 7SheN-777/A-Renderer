#include "Rasterizer.h"
#include <ppl.h>

void Rasterizer::BeginBatch()
{
	m_commands.clear();
	m_bands.resize((GetHeight() + bandHeight - 1) / bandHeight);
	for (auto& band : m_bands) band.clear();
	m_batching = true;
}

void Rasterizer::Queue(const Command& command, int minY, int maxY)
{
	minY = Max(0, minY);
	maxY = Min(GetHeight() - 1, maxY);
	if (minY > maxY) return;
	const size_t index = m_commands.size();
	m_commands.push_back(command);
	for (int band = minY / bandHeight; band <= maxY / bandHeight; ++band)
		m_bands[band].push_back(index);
}

void Rasterizer::EndBatch()
{
	if (!m_batching) return;
	m_batching = false;
	// A band owns its color and depth rows; preserve submission order inside it.
	concurrency::parallel_for(size_t(0), m_bands.size(), [this](size_t band)
	{
		const int first = int(band) * bandHeight;
		const int last = Min(first + bandHeight, GetHeight()) - 1;
		for (size_t index : m_bands[band])
			DrawRows(m_commands[index], first, last);
	});
}

void Rasterizer::DrawRows(const Command& cmd, int first, int last)
{
	switch (cmd.type)
	{
	case Primitive::Line: LineRows(cmd.a, cmd.b, first, last, cmd.lineMode); break;
	case Primitive::Disc: DiscRows(cmd.center, cmd.radius, cmd.a.depth, cmd.a.color, first, last); break;
	case Primitive::Triangle: TriangleRows(cmd.a, cmd.b, cmd.c, first, last); break;
	}
}

int Rasterizer::GetWidth() const
{
	return m_framebuffer ? m_framebuffer->GetWidth() : 0;
}

int Rasterizer::GetHeight() const
{
	return m_framebuffer ? m_framebuffer->GetHeight() : 0;
}

// 深度测试版直线：depth / color 沿端点线性插值，再逐像素做深度测试
void Rasterizer::DrawLine(const Vertex& v0, const Vertex& v1, LineMode mode)
{
	if (m_batching)
	{
		Command cmd{Primitive::Line, v0, v1};
		cmd.lineMode = mode;
		Queue(cmd, Min(v0.position.y, v1.position.y), Max(v0.position.y, v1.position.y));
	}
	else
		LineRows(v0, v1, 0, GetHeight()-1, mode);
}

void Rasterizer::LineRows(const Vertex& v0, const Vertex& v1, int first, int last, LineMode mode)
{
	if (!Ready()) return;

	int x0 = v0.position.x, y0 = v0.position.y;
	int x1 = v1.position.x, y1 = v1.position.y;

	const int dx = std::abs(x1 - x0);
	const int dy = std::abs(y1 - y0);

	const int sx = (x0 < x1) ? 1 : -1;
	const int sy = (y0 < y1) ? 1 : -1;

	int err = dx - dy;

	// Bresenham 总步数 = 较大轴向差值，用它算插值参数 t
	const int steps = (dx > dy ? dx : dy);
	int step = 0;

	while (true)
	{
		const float t = (steps == 0) ? 0.0f : float(step) / float(steps);
		const float depth = v0.depth + (v1.depth - v0.depth) * t;

		if (y0 >= first && y0 <= last && (mode == LineMode::Overlay || m_framebuffer->DepthTestAndSet(x0, y0, depth)))
		{
			Color color;
			color.r = (uint8_t)(v0.color.r + (v1.color.r - v0.color.r) * t);
			color.g = (uint8_t)(v0.color.g + (v1.color.g - v0.color.g) * t);
			color.b = (uint8_t)(v0.color.b + (v1.color.b - v0.color.b) * t);
			color.a = (uint8_t)(v0.color.a + (v1.color.a - v0.color.a) * t);
			m_framebuffer->SetPixel(x0, y0, color);
		}

		if (x0 == x1 && y0 == y1)
			break;

		const int err2 = err * 2;

		if (err2 > -dy) {
			err -= dy;
			x0 += sx;
		}
		if (err2 < dx) {
			err += dx;
			y0 += sy;
		}

		++step;
	}
}

void Rasterizer::DrawLine(Vec2f a, Vec2f b, float depth, Color color)
{
	Vertex v0{ Vec2i{ int(roundf(a.x)), int(roundf(a.y)) }, depth, color };
	Vertex v1{ Vec2i{ int(roundf(b.x)), int(roundf(b.y)) }, depth, color };
	DrawLine(v0, v1);
}

// 逐行扫描线填充的实心圆盘，带深度测试
void Rasterizer::DrawDisc(Vec2f center, float radius, float depth, Color color)
{
	if (m_batching)
	{
		Command cmd{Primitive::Disc};
		cmd.center = center;
		cmd.radius = radius;
		cmd.a.color = color;
		cmd.a.depth = depth;
		Queue(cmd, int(floorf(center.y-radius)), int(ceilf(center.y+radius)));
	}
	else
		DiscRows(center, radius, depth, color, 0, GetHeight()-1);
}

void Rasterizer::DiscRows(Vec2f center, float radius, float depth, Color color, int first, int last)
{
	if (!Ready()) return;
	if (radius <= 0.0f) return;

	const int maxX = m_framebuffer->GetWidth() - 1;
	const int maxY = m_framebuffer->GetHeight() - 1;
	if (maxX < 0 || maxY < 0) return;

	const int yBegin = Max(first, int(floorf(center.y - radius)));
	const int yEnd = Min(last, int(ceilf(center.y + radius)));

	const float r2 = radius * radius;

	for (int y = yBegin; y <= yEnd; ++y)
	{
		// 用像素中心求该行在圆内的水平半跨度
		const float dyPix = (float(y) + 0.5f) - center.y;
		const float remain = r2 - dyPix * dyPix;
		if (remain < 0.0f) continue;

		const float halfSpan = sqrtf(remain);
		const int xBegin = Clamp(int(ceilf(center.x - halfSpan)), 0, maxX);
		const int xEnd = Clamp(int(floorf(center.x + halfSpan)), 0, maxX);

		for (int x = xBegin; x <= xEnd; ++x)
		{
			if (m_framebuffer->DepthTestAndSet(x, y, depth))
			{
				m_framebuffer->SetPixel(x, y, color);
			}
		}
	}
}

static int EdgeFunction(Vec2i a, Vec2i b, Vec2i c)
{
	return Cross(Vec2i{ b.x - a.x, b.y - a.y }, Vec2i{ c.x - a.x, c.y - a.y });
}

void Rasterizer::DrawTriangle(const Vertex& v0, const Vertex& v1, const Vertex& v2)
{
	if (m_batching)
		Queue({Primitive::Triangle, v0, v1, v2}, Min3(v0.position.y,v1.position.y,v2.position.y),
		      Max3(v0.position.y,v1.position.y,v2.position.y));
	else
		TriangleRows(v0, v1, v2, 0, GetHeight()-1);
}

void Rasterizer::TriangleRows(const Vertex& v0, const Vertex& v1, const Vertex& v2, int first, int last)
{
	if (!Ready()) return;

	const int area = EdgeFunction(v0.position, v1.position, v2.position);
	if (area == 0) return;

	int minX = Min3(v0.position.x, v1.position.x, v2.position.x);
	int maxX = Max3(v0.position.x, v1.position.x, v2.position.x);
	int minY = Min3(v0.position.y, v1.position.y, v2.position.y);
	int maxY = Max3(v0.position.y, v1.position.y, v2.position.y);

	minX = Clamp(minX, 0, m_framebuffer->GetWidth() - 1);
	maxX = Clamp(maxX, 0, m_framebuffer->GetWidth() - 1);
	minY = Max(minY, first);
	maxY = Min(maxY, last);

	for (int Y = minY; Y <= maxY; ++Y)
	{
		for (int X = minX; X <= maxX; ++X)
		{
			const Vec2i p{ X, Y };

			const float w0 = (float)EdgeFunction(v1.position, v2.position, p) / area;
			const float w1 = (float)EdgeFunction(v2.position, v0.position, p) / area;
			const float w2 = (float)EdgeFunction(v0.position, v1.position, p) / area;

			const bool inside = w0 >= 0 && w1 >= 0 && w2 >= 0;

			if (!inside) continue;

			if (m_framebuffer->DepthTestAndSet(X, Y, w0 * v0.depth + w1 * v1.depth + w2 * v2.depth))
			{
				Color color;
				color.r = (uint8_t)(w0 * v0.color.r + w1 * v1.color.r + w2 * v2.color.r);
				color.g = (uint8_t)(w0 * v0.color.g + w1 * v1.color.g + w2 * v2.color.g);
				color.b = (uint8_t)(w0 * v0.color.b + w1 * v1.color.b + w2 * v2.color.b);
				color.a = (uint8_t)(w0 * v0.color.a + w1 * v1.color.a + w2 * v2.color.a);
				m_framebuffer->SetPixel(X, Y, color);
			}
		}
	}
}
