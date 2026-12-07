#include "EngineCore/AI/AIController.h"
#include <cmath>

namespace EngineCore {
	AIController::AIController(const NavMesh* mesh, const GridMap* map, const ITargetable* player, const std::vector<Agent>* agents) : Mesh(mesh), Map(map), Player(player), Path(mesh, &Goal) {
		Path.Agents = agents;
	}

}