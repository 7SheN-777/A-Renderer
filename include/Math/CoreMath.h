// Vec2i、Vec2f、Vec3i、Vec3f、Vec4i、Vec4f 分别保存二维至四维的整数或浮点坐标与向量。
// Mat3x3 和 Mat4x4 保存矩阵元素；三维变换使用 Mat4x4 左乘列向量。
// Rect2f 用两个坐标轴的最小值和最大值描述二维范围。

#pragma once
#include <cmath>

// 2D, 3D, 4D vector and matrix structures
// here we define basic mathematical structures and operations for vectors and matrices, which are commonly used in graphics programming.

struct Vec2i 
{
	int x;
	int y;
};
struct Vec2f 
{
	float x;
	float y;
};

struct Vec3i
{
	int x;
	int y;
	int z;
};
struct Vec3f
{
	float x;
	float y;
	float z;
};

struct Vec4i
{
	int x;
	int y;
	int z;
	int w;
};
struct Vec4f
{
	float x;
	float y;
	float z;
	float w;
};

struct Mat3x3
{
	float rows[3][3];//rows[行][列]
};
struct Mat4x4
{
	float rows[4][4];//rows[行][列]
};

inline int Dot(Vec2i a, Vec2i b){return a.x * b.x + a.y * b.y;}
inline int Dot(Vec3i a, Vec3i b){return a.x * b.x + a.y * b.y + a.z * b.z;}
inline int Dot(Vec4i a, Vec4i b){return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;}
inline float Dot(Vec2f a, Vec2f b){return a.x * b.x + a.y * b.y;}
inline float Dot(Vec3f a, Vec3f b){return a.x * b.x + a.y * b.y + a.z * b.z;}
inline float Dot(Vec4f a, Vec4f b){return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;}

inline int Cross(Vec2i a, Vec2i b) { return a.x * b.y - a.y * b.x; }
inline Vec3f Cross(Vec3f a, Vec3f b){return Vec3f{
		a.y * b.z - a.z * b.y,
		a.z * b.x - a.x * b.z,
		a.x * b.y - a.y * b.x
	};}
inline float Cross(Vec2f a, Vec2f b){return a.x * b.y - a.y * b.x;}

inline float Length(Vec2f v) { return std::sqrt(Dot(v, v)); }
inline float Length(Vec3f v) { return std::sqrt(Dot(v, v)); }

inline Vec2f Normalize(Vec2f v) { float len = Length(v); return len > 0 ? Vec2f{ v.x / len, v.y / len } : Vec2f{ 0, 0 }; }
inline Vec3f Normalize(Vec3f v) { float len = Length(v); return len > 0 ? Vec3f{ v.x / len, v.y / len, v.z / len } : Vec3f{ 0, 0, 0 }; }

inline Vec2f operator-(const Vec2f a,const Vec2f b) { return Vec2f{ a.x - b.x, a.y - b.y }; }
inline Vec3f operator-(const Vec3f a, const Vec3f b) { return Vec3f{ a.x - b.x, a.y - b.y, a.z - b.z }; }
inline Vec3f operator+(const Vec3f a, const Vec3f b) { return Vec3f{ a.x + b.x, a.y + b.y, a.z + b.z }; }
inline Vec3f operator*(const Vec3f a, float b) { return Vec3f{ a.x * b, a.y * b, a.z * b }; }
inline Vec3f operator*(float b, const Vec3f a) { return Vec3f{ a.x * b, a.y * b, a.z * b }; }
inline Vec3f operator/(const Vec3f a, float b) { return Vec3f{ a.x / b, a.y / b, a.z / b }; }

// ---------------- Vec2f 运算（物理计算会大量用到） ----------------
// 说明：Vec2f 原本只有二元 operator-，补全其余重载
inline Vec2f operator+(const Vec2f a, const Vec2f b) { return Vec2f{ a.x + b.x, a.y + b.y }; }
inline Vec2f operator*(const Vec2f a, float b) { return Vec2f{ a.x * b, a.y * b }; }
inline Vec2f operator*(float b, const Vec2f a) { return Vec2f{ a.x * b, a.y * b }; }
inline Vec2f operator/(const Vec2f a, float b) { return Vec2f{ a.x / b, a.y / b }; }
inline Vec2f operator-(const Vec2f a) { return Vec2f{ -a.x, -a.y }; }

inline Vec2f& operator+=(Vec2f& a, const Vec2f b) { a.x += b.x; a.y += b.y; return a; }
inline Vec2f& operator-=(Vec2f& a, const Vec2f b) { a.x -= b.x; a.y -= b.y; return a; }
inline Vec2f& operator*=(Vec2f& a, float b) { a.x *= b; a.y *= b; return a; }
inline Vec2f& operator/=(Vec2f& a, float b) { a.x /= b; a.y /= b; return a; }

// 平方长度，比 Length 少一次开方，做距离比较/能量统计时更合适
inline float LengthSq(Vec2f v) { return Dot(v, v); }
inline Vec2f Zero2f() { return Vec2f{ 0.0f, 0.0f }; }
inline Vec2f Lerp(Vec2f a, Vec2f b, float t) { return a + (b - a) * t; }


inline Vec4f Multiply(const Mat4x4& m, const Vec4f& v) { 
	return {
		m.rows[0][0] * v.x + m.rows[0][1] * v.y + m.rows[0][2] * v.z + m.rows[0][3] * v.w,
		m.rows[1][0] * v.x + m.rows[1][1] * v.y + m.rows[1][2] * v.z + m.rows[1][3] * v.w,
		m.rows[2][0] * v.x + m.rows[2][1] * v.y + m.rows[2][2] * v.z + m.rows[2][3] * v.w,
		m.rows[3][0] * v.x + m.rows[3][1] * v.y + m.rows[3][2] * v.z + m.rows[3][3] * v.w
	};
}
inline Mat4x4 Multiply(const Mat4x4& a, const Mat4x4& b) {
	Mat4x4 result = {};
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) {
			result.rows[i][j] = a.rows[i][0] * b.rows[0][j] +
								a.rows[i][1] * b.rows[1][j] +
								a.rows[i][2] * b.rows[2][j] +
								a.rows[i][3] * b.rows[3][j];
		}
	}
	return result;
}
inline Mat4x4 Multiply(const Mat4x4& a, const int b) {
	Mat4x4 result = {};
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) {
			result.rows[i][j] = a.rows[i][j] * b;
		}
	}
	return result;
}
inline Mat4x4 Identity() {
	return {
		{
			{1, 0, 0, 0},
			{0, 1, 0, 0},
			{0, 0, 1, 0},
			{0, 0, 0, 1}
		}
	};
}

inline Mat4x4 Translation(const Vec3f& t) {
	return {
		{
			{1, 0, 0, t.x},
			{0, 1, 0, t.y},
			{0, 0, 1, t.z},
			{0, 0, 0, 1}
		}
	};
}

inline Mat4x4 Scale(const Vec3f& s) {
	return {
		{
			{s.x, 0, 0, 0},
			{0, s.y, 0, 0},
			{0, 0, s.z, 0},
			{0, 0, 0, 1}
		}
	};
}

//传入的应是弧度制角度
inline Mat4x4 RotationX(float angle) {
	float c = std::cos(angle);
	float s = std::sin(angle);
	return {
		{
			{1, 0, 0, 0},
			{0, c, -s, 0},
			{0, s, c, 0},
			{0, 0, 0, 1}
		}
	};
}

inline Mat4x4 RotationY(float angle) {
	float c = std::cos(angle);
	float s = std::sin(angle);
	return {
		{
			{c, 0, s, 0},
			{0, 1, 0, 0},
			{-s, 0, c, 0},
			{0, 0, 0, 1}
		}
	};
}

inline Mat4x4 RotationZ(float angle) {
	float c = std::cos(angle);
	float s = std::sin(angle);
	return {
		{
			{c, -s, 0, 0},
			{s, c, 0, 0},
			{0, 0, 1, 0},
			{0, 0, 0, 1}
		}
	};
}

template <typename T>
inline T Abs(T v) { return v < 0 ? -v : v; }

template <typename T>
inline T Min(T a, T b) { return a < b ? a : b; }

template <typename T>
inline T Max(T a, T b) { return a > b ? a : b; }

template <typename T>
inline T Min3(T a, T b, T c) { return Min(Min(a, b), c); }

template <typename T>
inline T Max3(T a, T b, T c) { return Max(Max(a, b), c); }

template <typename T>
inline T Clamp(T v, T lo, T hi) {
	return v < lo ? lo : (v > hi ? hi : v);
} 


// 2D rectangle structure
struct Rect2f
{
	float MinX;
	float MaxX;
	float MinY;
	float MaxY;
};