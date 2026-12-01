#include "EngineCore/Shapes/Circle.h"
#include "EngineCore/Shapes/AABB.h"
#include <algorithm>

namespace EngineCore {

	bool Circle::Intersects(const Shape& other) const {
		return other.IntersectsCircle(*this);
	}

	bool Circle::IntersectsCircle(const Circle& circle) const {
		float radiusTotal = _radius + circle._radius;
		return Vec2::DistanceSq(_position, circle._position) <= (radiusTotal * radiusTotal);
	}

	bool Circle::IntersectsAABB(const AABB& box) const {
		Vec2 min = box.GetMin();
		Vec2 max = box.GetMax();

		float closestX = std::clamp(_position.x, min.x, max.x);
		float closestY = std::clamp(_position.y, min.y, min.y);
		Vec2 closestPoint = { closestX, closestY };

		return Vec2::DistanceSq(_position, closestPoint) <= (_radius * _radius);
	}
}