#pragma once
#include <array>
#include <memory>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include "EngineCore/AI/ITargetable.h"
#include "EngineCore/AI/Agent.h"
#include "EngineCore/AI/NavMesh.h"
#include "EngineCore/AI/PathFollowBehaviour.h"

namespace EngineCore {
	enum class AIStateID { PATROL, INVESTIGATE, HUNT, AMBUSH, STUN, COUNT};

	struct VecTarget : ITargetable {
		Vec2 Pos{ 0.0f,0.0f };
		Vec2 GetTargetPosition() const override { return Pos; }
	};

	class AIController;

	class AIState {
	public:
		virtual ~AIState() = default;
		virtual void Enter(AIController&) {}
		virtual void Think(AIController&, const Agent&, float dt) = 0;
	};

	std::unique_ptr<AIState> CreateAIState(AIStateID id);

	class AIController : public SteeringBehaviour {
	public:
		float VisionRange = 260.0f;
		float AmbushEnterDistance = 288.0f;
		float AmbushExitDistance = 144.0f;
		float LoseSightTime = 2.0f;

		const NavMesh* Mesh = nullptr;
		const GridMap* Map = nullptr;
		const ITargetable* Player = nullptr;
		Vec2 PlayerPos{}, PlayerVel{}, LastKnownPos{};
		bool CanSeePlayer = false, HasLastKnown = false;
		float DistanceToPlayer = 0.0f;
		float StunTime = 0.0f;
		float Timer = 0.0f;
		float AmbushLookAheadMax = 1.5f;
		float RepathInterval = 0.35f;
		float PatrolSpeedScale = 0.6f;
		float InvestigateTime = 2.0f;

		VecTarget Goal;
		PathFollowBehaviour Path;
		AIStateID Current = AIStateID::PATROL;

		AIController(const NavMesh* mesh, const GridMap* map, const ITargetable* player, const std::vector<Agent>* agents);

		AIController(const AIController&) = delete;
		AIController& operator=(const AIController&) = delete;

		void ChangeState(AIStateID next);
		void Stun(float seconds);
		void Update(const Agent& agent, float dt);
		Vec2 CalculateSteeringForce(const Agent& agent) override;

		bool IsWall(Vec2 p) const;

	private:
		std::array<std::unique_ptr<AIState>, (size_t)AIStateID::COUNT> m_States;
		Vec2 m_PrevPlayerPos{};
		bool m_FirstFrame = true;

		void Sense(const Agent& agent, float dt);
		bool HasLineOfSight(Vec2 a, Vec2 b) const;
	};
}
