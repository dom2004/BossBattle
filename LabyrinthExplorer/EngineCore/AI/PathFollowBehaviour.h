#pragma once
#include "SteeringBehaviour.h"
#include "Agent.h"
#include "NavMesh.h"
#include <vector>

namespace EngineCore {
	class PathFollowBehaviour : public SteeringBehaviour {
	public:
		const NavMesh* Mesh = nullptr;
		const ITargetable* Target = nullptr;
		float WaypointRadius = 14.0f;
		float RepathThreshold = 24.0f;

		std::vector<Vec2> CurrentPath;
		size_t CurrentWaypointIndex = 0;

		PathFollowBehaviour(const NavMesh* mesh, const ITargetable* target, float waypointRadius = 14.0f) : Mesh(mesh), Target(target), WaypointRadius(waypointRadius) {}

		Vec2 CalculateSteeringForce(const Agent& agent) override {
			if (!Mesh || !Target) return { 0.0f, 0.0f };

			Vec2 agentPos = agent.GetPosition();
			Vec2 targetPos = Target->GetTargetPosition();

			bool needsRepath = CurrentPath.empty() || CurrentWaypointIndex >= CurrentPath.size() || (targetPos - m_LastTargetPos).Length() > RepathThreshold;

			if (needsRepath) {
				auto newPath = Mesh->GetAStarPath(agentPos, targetPos);
				if (!newPath.empty()) {
					CurrentPath = Mesh->GetAStarPath(agentPos, targetPos);
					m_LastTargetPos = targetPos;
					CurrentWaypointIndex = (CurrentPath.size() > 2) ? 2 : (CurrentPath.size() > 1 ? 1 : 0);
				}
			}

			if (CurrentPath.empty() || CurrentWaypointIndex >= CurrentPath.size()) {
				return { 0.0f, 0.0f };
			}

			Vec2 waypoint = CurrentPath[CurrentWaypointIndex];
			if ((waypoint - agentPos).Length() <= WaypointRadius) {
				CurrentWaypointIndex++;
				if (CurrentWaypointIndex >= CurrentPath.size()) {
					return { 0.0f, 0.0f };
				}
				waypoint = CurrentPath[CurrentWaypointIndex];
			}

			Vec2 toWaypoint = waypoint - agentPos;
			if (toWaypoint.LengthSq() < 0.0001f) return { 0.0f, 0.0f };

			Vec2 desiredVelocity = toWaypoint.Normalised() * agent.MaxSpeed;
			return desiredVelocity - agent.GetVelocity();
		}

		void ClearPath() {
			CurrentPath.clear();
			CurrentWaypointIndex = 0;
		}
	private:
		Vec2 m_LastTargetPos{ -9999.0f, -9999.0f };
	};

}
