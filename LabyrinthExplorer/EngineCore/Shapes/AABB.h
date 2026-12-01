#pragma once
#include "EngineCore/Shapes/Shape.h"

namespace EngineCore {
	class AABB : public Shape {
	public: 
		Vec2 _halfExtents;

		AABB() = default;
		AABB(const Vec2& center, float width, float height) : 
			Shape(center), _halfExtents{ width * 0.5f, height * 0.5f } { }

		Vec2 GetMin() const;
		Vec2 GetMax() const;
		Vec2 GetSize() const;

		bool Intersects(const Shape& other) const override;
		bool IntersectsCircle(const Circle& circle) const override;
		bool IntersectsAABB(const AABB& box) const override;
	};
}