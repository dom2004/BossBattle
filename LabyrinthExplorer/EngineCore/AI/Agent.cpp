#include "Agent.h"
#include <cmath>

namespace EngineCore {
	Agent::Agent(const Vec2& position, float heading, SteeringBehaviour* behaviour, float radius) : Heading(heading), Radius(radius), _behaviour(behaviour), _physicsObject(1.0f, position) {}

	Vec2 Agent::GetFacingVector() const {
		return { std::sin(Heading), -std::cos(Heading) };
	}

	Vec2 Agent::GetTargetPosition() const {
		return GetPosition() - GetFacingVector() * TrailDistance;
	}

	void Agent::AlignHeadingToVelocity() {
		Vec2 vel = _physicsObject.GetVelocity();
		if (vel.LengthSq() > 1.0f) {
			Heading = std::atan2(vel.x, -vel.y);
		}
	}
	
	void Agent::Update(float dt) {
		if (_behaviour != nullptr) {
			Vec2 steering = _behaviour->CalculateSteeringForce(*this);
			_physicsObject.ApplyForce(steering * Steering);
		}

		_physicsObject.Update(dt);

		Vec2 vel = _physicsObject.GetVelocity();
		if (vel.Length() > MaxSpeed) {
			_physicsObject.SetVelocity(vel.Normalised() * MaxSpeed);
		}

		AlignHeadingToVelocity();
	}

}


