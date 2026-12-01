#pragma once
#include "cmath"


/// <summary> This class 
/// Represents a 2D mathematical vector used for positions, velocities,
/// forces and directional calculations across the physics and AI components.
/// </summary>
namespace EngineCore {
	struct Vec2 {

		float x = 0.0f;
		float y = 0.0f;

		// Basic operators 
		Vec2 operator+(const Vec2& rhs) const { return { x + rhs.x, y + rhs.y }; }
		Vec2 operator-(const Vec2& rhs) const { return { x - rhs.x, y - rhs.y }; }
		Vec2 operator*(float scalar) const { return { x * scalar, y * scalar}; }
		Vec2 operator/(float scalar) const { return { x / scalar, y / scalar }; }

		Vec2& operator+=(const Vec2& rhs) { x += rhs.x; y += rhs.y; return *this; }
		Vec2& operator-=(const Vec2& rhs) { x -= rhs.x; y -= rhs.y; return *this; }
		Vec2& operator*=(float scalar) { x *= scalar; y *= scalar; return *this; }

		/// <summary>
		/// Calculates the 
		/// </summary>
		/// <returns></returns>
		float LengthSq() const { return x * x + y * y; }

		float Length() const { return std::sqrt(LengthSq()); }

		Vec2 Normalised() const {
			float len = Length();
			return (len > 0.0001f) ? Vec2{ x / len, y / len } : Vec2{ 0.0f, 0.0f };
		}

		static float DotProduct(const Vec2& a, const Vec2& b) {
			return a.x * b.x + a.y * b.y;
		}

		static float Distance(const Vec2& a, const Vec2& b) {
			return (b - a).Length();
		}

		static float DistanceSq(const Vec2& a, const Vec2& b) {
			return (b - a).LengthSq();
		}

	};

	inline Vec2 operator*(float scalar, const Vec2& v) {
		return { v.x * scalar, v.y * scalar };
	}
}
