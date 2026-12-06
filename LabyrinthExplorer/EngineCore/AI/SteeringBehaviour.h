#pragma once
#include "EngineCore/Math/Vec2.h"

namespace EngineCore {
	class Agent;

	class SteeringBehaviour {
	public:
		virtual ~SteeringBehaviour() = default;
		virtual Vec2 CalculateSteeringForce(const Agent& agent) = 0;
	};
}
