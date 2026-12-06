#pragma once
#include "EngineCore/Math/Vec2.h"
#include "EngineCore/AI/ITargetable.h"
#include "EngineCore/AI/PhysicsObject.h"
#include "EngineCore/AI/SteeringBehaviour.h"

//Transfer c# code that is used for AI agents to C++ and implement it here. This will be used for the hunter AI and any other AI that is added in the future.

namespace EngineCore {
	class Agent : public ITargetable
	{
	public:
		Agent(const Vec2& position, float heading = 0.0f, SteeringBehaviour* behaviour = nullptr, float radius = 16.0f);
		virtual ~Agent() = default;

		float Heading = 0.0f;
		float MaxSpeed = 150.0f;
		float Steering = 10.0f;
		float TrailDistance = 16.0f;
		float Radius = 16.0f;

		Vec2 GetFacingVector() const;
		Vec2 GetTargetPosition() const override;

		Vec2 GetPosition() const { return _physicsObject.GetPosition(); }
		void SetPosition(const Vec2& pos) { _physicsObject.SetPosition(pos); }

		Vec2 GetVelocity() const { return _physicsObject.GetVelocity(); }
		void SetVelocity(const Vec2& vel) { _physicsObject.SetVelocity(vel); }

		PhysicsObject& GetPhysics() { return _physicsObject; }
		const PhysicsObject& GetPhysics() const { return _physicsObject; }

		SteeringBehaviour* GetBehaviour() const { return _behaviour; }
		void SetBehaviour(SteeringBehaviour* behaviour) { _behaviour = behaviour; }

		void AlignHeadingToVelocity();
		virtual void Update(float dt);

	protected:
		SteeringBehaviour* _behaviour = nullptr;
		PhysicsObject _physicsObject;
	};

}

