#include "EngineCore/AI/AIController.h"
#include <algorithm>
#include <cstdlib>

namespace EngineCore {
	namespace {
		struct PatrolState : AIState {
			void Enter(AIController& ai) override { ai.Path.SpeedScale = ai.PatrolSpeedScale; PickPoint(ai); }
			void Think(AIController& ai, const Agent& agent, float) override {
				if (ai.CanSeePlayer) return ai.ChangeState(AIStateID::HUNT);
				if ((ai.Goal.Pos - agent.GetPosition()).Length() < 24.0f) PickPoint(ai);
			}
			void PickPoint(AIController& ai) {
				const auto& nodes = ai.Mesh->graph.GetNodes();
				ai.Goal.Pos = nodes[std::rand() % nodes.size()].GetCentre();
			}
		};

		struct InvestigateState : AIState {
			void Enter(AIController& ai) override {
				if (!ai.HasLastKnown) {
					ai.ChangeState(AIStateID::PATROL);
					return;
				}
				ai.Path.SpeedScale = 0.8f;
				ai.Goal.Pos = ai.LastKnownPos;
				ai.Timer = 0.0f;
			}

			void Think(AIController& ai, const Agent& agent, float dt) override {
				if (ai.CanSeePlayer) return ai.ChangeState(AIStateID::HUNT);
				if ((ai.Goal.Pos - agent.GetPosition()).Length() < 24.0f) {
					ai.Timer += dt;
					if (ai.Timer > 2.0f) ai.ChangeState(AIStateID::PATROL);
				}
			}
		};

		struct HuntState : AIState {
			void Enter(AIController& ai) override { ai.Path.SpeedScale = 1.0f; ai.Timer = 0.0f; }
			void Think(AIController& ai, const Agent&, float dt) override {
				ai.Goal.Pos = ai.CanSeePlayer ? ai.PlayerPos : ai.LastKnownPos;
				ai.Timer = ai.CanSeePlayer ? 0.0f : ai.Timer + dt;
				if (!ai.CanSeePlayer && ai.Timer > ai.LoseSightTime) return ai.ChangeState(AIStateID::INVESTIGATE);
				if (ai.CanSeePlayer && ai.DistanceToPlayer > ai.AmbushEnterDistance)
					ai.ChangeState(AIStateID::AMBUSH);
			}
		};

		struct AmbushState : AIState {
			void Enter(AIController& ai) override { ai.Path.SpeedScale = 0.9f; ai.Timer = 0.0f; }
			void Think(AIController& ai, const Agent& agent, float dt) override {
				ai.Timer = ai.CanSeePlayer ? 0.0f : ai.Timer + dt;
				if (ai.Timer > ai.LoseSightTime) return ai.ChangeState(AIStateID::	INVESTIGATE);
				if (ai.DistanceToPlayer < ai.AmbushExitDistance) return ai.ChangeState(AIStateID::HUNT);

				float t = std::min(ai.DistanceToPlayer / agent.MaxSpeed, 1.5f);
				Vec2 predicted = ai.PlayerPos + ai.PlayerVel * t;

				Vec2 d = predicted - ai.PlayerPos;
				float length = d.Length();
				Vec2 best = ai.PlayerPos;
				if (length > 1.0f) {
					Vec2 step = d / length * 8.0f;
					Vec2 p = ai.PlayerPos;
					for (float s = 0.0f; s < length; s += 8.0f, p += step) {
						if (ai.IsWall(p)) break;
						best = p;
					}
				}
				ai.Goal.Pos = best;
			}
		};

		struct StunState : AIState {
			void Enter(AIController& ai) override { ai.Timer = ai.StunTime; }
			void Think(AIController& ai, const Agent&, float dt) override {
				ai.Timer -= dt;
				if (ai.Timer <= 0) {
					ai.ChangeState(ai.HasLastKnown ? AIStateID::INVESTIGATE : AIStateID::PATROL);
				}
			}
		};
	}

	std::unique_ptr<AIState> CreateAIState(AIStateID id) {
		switch (id) {
		case AIStateID::PATROL: return std::make_unique<PatrolState>();
		case AIStateID::INVESTIGATE: return std::make_unique<InvestigateState>();
		case AIStateID::HUNT: return std::make_unique<HuntState>();
		case AIStateID::AMBUSH: return std::make_unique<AmbushState>();
		case AIStateID::STUN: return std::make_unique<StunState>();
		default: return nullptr;
		}
	}
}