#pragma once
#include "EngineCore/Shapes/Shape.h"

namespace EngineCore {
	class Circle : public Shape {
	public:
		float _radius = 16.0f;

		Circle() = default;
		Circle(const Vec2& center, float r) : Shape(center), _radius(r) {}

		bool Intersects(const Shape& other) const override;
		bool IntersectsCircle(const Circle& circle) const override;
		bool IntersectsAABB(const AABB& box) const override;
	};
}
