#include "EngineCore/AI/AIController.h"
#include <cmath>

namespace EngineCore {
	AIController::AIController(const NavMesh* mesh, const GridMap* map, const ITargetable* player, const std::vector<Agent>* agents) : Mesh(mesh), Map(map), Player(player), Path(mesh, &Goal) {
		Path.Agents = agents;
		for (int i = 0; i < (int)AIStateID::COUNT; ++i)
			m_States[i] = CreateAIState((AIStateID)i);
		ChangeState(AIStateID::PATROL);
	}

	void AIController::ChangeState(AIStateID next) {
		Current = next;
		Path.ClearPath();
		m_States[(int)next]->Enter(*this);
	}

	void AIController::Stun(float seconds) {
		StunTime = seconds;
		ChangeState(AIStateID::STUN);
	}

	void AIController::Update(const Agent& agent, float dt) {
		Sense(agent, dt);
		m_States[(int)Current]->Think(*this, agent, dt);
	}

	Vec2 AIController::CalculateSteeringForce(const Agent& agent) {
		if (Current == AIStateID::STUN)
			return agent.GetVelocity() * -4.0f;
		return Path.CalculateSteeringForce(agent);
	}

	void AIController::Sense(const Agent& agent, float dt) {
		PlayerPos = Player->GetTargetPosition();
		Vec2 raw = (m_FirstFrame || dt <= 0.0f) ? Vec2{ 0,0 } : (PlayerPos - m_PrevPlayerPos) / dt;
		PlayerVel = PlayerVel * 0.8f + raw * 0.2f;
		m_PrevPlayerPos = PlayerPos;
		m_FirstFrame = false;

		Vec2 pos = agent.GetPosition();
		DistanceToPlayer = (PlayerPos - pos).Length();
		CanSeePlayer = DistanceToPlayer <= VisionRange && HasLineOfSight(pos, PlayerPos);
		if (CanSeePlayer) { LastKnownPos = PlayerPos; HasLastKnown = true; }
	}

	bool AIController::HasLineOfSight(Vec2 a, Vec2 b) const {
		Vec2 d = b - a;
		float length = d.Length();
		if (length < 1.0f) return true;
		Vec2 step = d / length * 8.0f;
		Vec2 p = a;
		for (float t = 0.0f; t < length; t += 8.0f, p += step)
			if (IsWall(p)) return false;
		return true;
	}

	bool AIController::IsWall(Vec2 p) const {
		int c = (int)std::floor(p.x / Map->GetTileSize());
		int r = (int)std::floor(p.y / Map->GetTileSize());
		if (c < 0 || r < 0 || c >= Map->GetCols() || r >= Map->GetRows()) return true;
		return Map->GetTileType(c, r) == TileType::Wall;
	}
}