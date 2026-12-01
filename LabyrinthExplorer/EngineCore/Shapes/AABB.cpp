#include "EngineCore/Shapes/AABB.h"
#include "EngineCore/Shapes/Circle.h"

namespace EngineCore {

	Vec2 AABB::GetMin() const {
		return _position - _halfExtents;
	}

	Vec2 AABB::GetMax() const {
		return _position + _halfExtents;
	}

	Vec2 AABB::GetSize() const {
		return _halfExtents * 2.0f;
	}

	bool AABB::Intersects(const Shape& other) const {
		return other.IntersectsAABB(*this);
	}

	bool AABB::IntersectsCircle(const Circle& circle) const {
		return circle.IntersectsAABB(*this);
	}

	bool AABB::IntersectsAABB(const AABB& box) const {
		Vec2 aMin = GetMin();
		Vec2 aMax = GetMax();
		Vec2 bMin = box.GetMin();
		Vec2 bMax = box.GetMax();

		return (aMin.x <= bMax.x && aMax.x >= bMin.x) && (aMin.y <= bMin.y && bMax.y >= bMin.y);
	}
}