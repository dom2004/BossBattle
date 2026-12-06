#include "PhysicsObject.h"
#include <algorithm>
#include <cmath>

namespace EngineCore {
	PhysicsObject::PhysicsObject(float mass, const Vec2& position)
		: _mass(mass > 0.0001 ? mass : 1.0f), _position(position), _previousPosition(position) {
	}	

	void PhysicsObject::ApplyForce(const Vec2& force) {
		_force += force;
	}

	void PhysicsObject::ApplyGravity() {
		const float gravityStrength = 9.81f;
		_force.y += gravityStrength * _mass;
	}

	void PhysicsObject::ApplyImpulse(const Vec2& changeInVelocity, float dt) {
		if (dt <= 0.0001f) return;
		Vec2 force = changeInVelocity * _mass / dt;
		ApplyForce(force);
	}

	void PhysicsObject::Update(float dt) {
		if (dt <= 0.0001f) return;
		_previousPosition = _position;
		Vec2 acceleration = _force / _mass;
		_velocity += acceleration * dt;
		_position += _velocity * dt;
		_force = { 0.0f, 0.0f };
	}

	void PhysicsObject::RevertToPreviousPosition() {
		_position = _previousPosition;
	}

	void PhysicsObject::ResolveWallCollisions(const GridMap& map, float radius) {
		GridCoord gridCoord = map.WorldToGrid(_position);

		for (int r = gridCoord.row - 1; r <= gridCoord.row + 1; ++r) {
			for (int c = gridCoord.col - 1; c <= gridCoord.col + 1; ++c) {
				if (map.IsWalkable(c, r)) continue;
				Vec2 tileCenter = map.GridToWorldCenter(c, r);
				float half = map.GetTileSize() * 0.5f;
				float closestX = std::clamp(_position.x, tileCenter.x - half, tileCenter.x + half);
				float closestY = std::clamp(_position.y, tileCenter.y - half, tileCenter.y + half);
				float dx = _position.x - closestX;
				float dy = _position.y - closestY;
				float distanceSq = dx * dx + dy * dy;

				if (distanceSq < radius * radius) {
					float distance = std::sqrt(distanceSq);
					if (distance > 0.0001f) {
						float overlap = radius - distance;
						Vec2 correction = { dx / distance, dy / distance };
						_position += correction * overlap;

						float vn = _velocity.x * correction.x + _velocity.y * correction.y;
						if (vn < 0.0f) {
							_velocity -= correction * vn;
						}
					}
				}
			}
		}
	}
}
