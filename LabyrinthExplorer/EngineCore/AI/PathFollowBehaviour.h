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
		const std::vector<Agent>* Agents = nullptr;
		float WaypointRadius = 16.0f;
		float SeparationWeight = 3.0f;
		float SeparationRadius = 40.0f;
		float SpeedScale = 1.0f;

		std::vector<Vec2> CurrentPath;
		size_t CurrentWaypointIndex = 0;

		PathFollowBehaviour(const NavMesh* mesh, const ITargetable* target, float waypointRadius = 14.0f) : Mesh(mesh), Target(target), WaypointRadius(waypointRadius) {}

		Vec2 CalculateSteeringForce(const Agent& agent) override {
			if (!Mesh || !Target) return { 0.0f, 0.0f };

			Vec2 force = CalculatePathForce(agent) + CalculateSeparation(agent) * SeparationWeight;
			return force;
		}

		void ClearPath() {
			CurrentPath.clear();
			CurrentWaypointIndex = 0;
			m_HasLastTargetNode = false;
		}
	private:
		NavMesh::NodeID m_LastTargetNode{};
		bool m_HasLastTargetNode = false;

		Vec2 CalculatePathForce(const Agent& agent) {
			Vec2 agentPos = agent.GetPosition();
			Vec2 targetPos = Target->GetTargetPosition();

			NavMesh::NodeID targetNode = Mesh->PointInsideNode(targetPos);
			bool pathFinished = CurrentPath.empty() || CurrentWaypointIndex >= CurrentPath.size();
			bool targetChanged = !m_HasLastTargetNode || targetNode != m_LastTargetNode;

			if (pathFinished || targetChanged) {
				auto newPath = Mesh->GetAStarPath(agentPos, targetPos);
				if (!newPath.empty()) {
					CurrentPath = std::move(newPath);
					m_LastTargetNode = targetNode;
					m_HasLastTargetNode = true;
					CurrentWaypointIndex = (CurrentPath.size() > 2) ? 2 : (CurrentPath.size() > 1 ? 1 : 0);
				}
			}

			if (CurrentPath.empty() || CurrentWaypointIndex >= CurrentPath.size())
				return { 0.0f, 0.0f };

			Vec2 waypoint = CurrentPath[CurrentWaypointIndex];
			if ((waypoint - agentPos).Length() <= WaypointRadius) {
				CurrentWaypointIndex++;
				if (CurrentWaypointIndex >= CurrentPath.size())
					return { 0.0f, 0.0f };
				waypoint = CurrentPath[CurrentWaypointIndex];
			}

			Vec2 toWaypoint = waypoint - agentPos;
			if (toWaypoint.LengthSq() < 0.0001f) return { 0.0f, 0.0f };

			Vec2 desiredVelocity = toWaypoint.Normalised() * agent.MaxSpeed;
			return desiredVelocity - agent.GetVelocity();
		}

		Vec2 CalculateSeparation(const Agent& agent) const {
			if (!Agents) return { 0.0f,0.0f };

			Vec2 agentPos = agent.GetPosition();
			Vec2 push{ 0.0f,0.0f };

			for (const Agent& other : *Agents) {
				if (&other == &agent) continue;

				Vec2 away = agentPos - other.GetPosition();
				float distanceSq = away.LengthSq();
				if (distanceSq >= SeparationRadius * SeparationRadius) continue;

				if (distanceSq < 0.0001f) {
					away = { 1.0f,1.0f };
					distanceSq = 1.0f;
				}

				float distance = std::sqrt(distanceSq);
				float strength = (SeparationRadius - distance) / SeparationRadius;
				push += (away / distance) * strength;
			}

			if (push.LengthSq() < 0.0001f) return { 0.0f,0.0f };
			return push.Normalised() * agent.MaxSpeed;
		}
	};

}
