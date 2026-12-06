#pragma once
#include "EngineCore/Math/Vec2.h"
#include "EngineCore/World/GridMap.h"

namespace EngineCore
{
	class PhysicsObject
	{
	public:
		PhysicsObject(float mass = 1.0f, const Vec2& position = { 0.0f, 0.0f });
		virtual ~PhysicsObject() = default;

		Vec2 GetPosition() const { return _position; }
		void SetPosition(const Vec2& position) { _position = position; }

		Vec2 GetPreviousPosition() const { return _previousPosition; }

		Vec2 GetVelocity() const { return _velocity; }
		void SetVelocity(const Vec2& velocity) { _velocity = velocity; }

		float GetMass() const { return _mass; }

		void ApplyForce(const Vec2& force);
		void ApplyGravity();
		void ApplyImpulse(const Vec2& changeInVelocity, float dt);

		virtual void Update(float dt);
		void RevertToPreviousPosition();

		void ResolveWallCollisions(const GridMap& gridMap, float radius);

	private:
		float _mass;
		Vec2 _position;
		Vec2 _previousPosition;
		Vec2 _velocity{ 0.0f, 0.0f };
		Vec2 _force{ 0.0f, 0.0f };
	};
}

