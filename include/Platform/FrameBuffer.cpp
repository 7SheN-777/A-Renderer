#include "FrameBuffer.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
FrameBuffer::FrameBuffer(int width, int height)
{
	Resize(width, height);
}

void FrameBuffer::Resize(int width, int height)
{
	if (width <= 0 || height <= 0)
	{
		width = 0;
		height = 0;
	}
	if (width == CurrentWindowWidth && height == CurrentWindowHeight)
		return;

	CurrentWindowWidth = width;
	CurrentWindowHeight = height;
	
	const std::size_t count = 
		static_cast<std::size_t>(width)*
		static_cast<std::size_t>(height);

	pixels.assign(count, 0u);  // 重新分配并清空
	depthPixels.assign(
		count,
		std::numeric_limits<float>::infinity()
	);
}

bool FrameBuffer::Empty() const
{
	if(pixels.empty())
		return true;
	return false;
}

int FrameBuffer::GetHeight() const
{
	return CurrentWindowHeight;
}

int FrameBuffer::GetWidth() const
{
	return CurrentWindowWidth;
}

void FrameBuffer::SetPixelRaw(int x, int y, uint32_t pixel)
{
	if(x >= 0 && x < CurrentWindowWidth && y >= 0 && y < CurrentWindowHeight)
	{
		pixels[y * CurrentWindowWidth + x] = pixel;
	}
}

void FrameBuffer::SetPixel(int x, int y, Color color)
{
	if(x >= 0 && x < CurrentWindowWidth && y >= 0 && y < CurrentWindowHeight)
	{
		pixels[y * CurrentWindowWidth + x] = Pack(color);
	}
}

uint32_t FrameBuffer::GetPixelRaw(int x, int y) const
{
	if(x >= 0 && x < CurrentWindowWidth && y >= 0 && y < CurrentWindowHeight)
	{
		return pixels[y * CurrentWindowWidth + x];
	}
	return 0;
}

Color FrameBuffer::GetPixel(int x, int y) const
{
	if(x >= 0 && x < CurrentWindowWidth && y >= 0 && y < CurrentWindowHeight)
	{
		return UnPack(pixels[y * CurrentWindowWidth + x]);
	}
	return Color();
}

void FrameBuffer::Clear(Color color)
{
	if (pixels.empty()) return;

	uint32_t packed = Pack(color);

	if (packed == 0) {
		std::memset(pixels.data(), 0, pixels.size() * sizeof(uint32_t));
	}
	else {
		std::fill(pixels.begin(), pixels.end(), packed);
	}
}

void FrameBuffer::ClearDepth()
{
	std::fill(depthPixels.begin(), depthPixels.end(), std::numeric_limits<float>::infinity());
}

bool FrameBuffer::DepthTestAndSet(int x, int y, float depth)
{
	if (x < 0 || x >= CurrentWindowWidth || y < 0 || y >= CurrentWindowHeight)
		return false;

	const std::size_t index = static_cast<std::size_t>(y) * CurrentWindowWidth + x;

	if (depth < depthPixels[index])
	{
		depthPixels[index] = depth;
		return true;
	}

	return false;
}


