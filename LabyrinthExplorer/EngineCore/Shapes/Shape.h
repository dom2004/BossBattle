#pragma once
#include "EngineCore/Math/Vec2.h"

namespace EngineCore {
	
	class Circle;
	class AABB;

	class Shape {
	public:
		Vec2 _position;

		Shape() = default;
		explicit Shape(const Vec2& pos) : _position(pos) {}
		virtual ~Shape() = default;

		virtual bool Intersects(const Shape& other) const = 0;

		virtual bool IntersectsCircle(const Circle& circle) const = 0;

		virtual bool IntersectsAABB(const AABB& box) const = 0;
	};
}
