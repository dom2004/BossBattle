#include "NavMesh.h"
#include <queue>
#include <limits>
#include <algorithm>
#include <cmath>

namespace EngineCore {
	void NavMesh::BuildFromGrid(const GridMap& map) {
		graph.Clear();

		const int cols = map.GetCols();
		const int rows = map.GetRows();
		const float tileSize = map.GetTileSize();

		std::vector<std::vector<NodeID>> gridNodeIds(rows, std::vector<NodeID>(cols, GraphType::InvalidNodeId));

		for (int r = 0; r < rows; ++r) {
			for (int c = 0; c < cols; ++c) {
				if (map.GetTileType(c, r) != TileType::Wall) {
					Vec2 minPos{ c * tileSize, r * tileSize };
					Vec2 maxPos{ (c + 1) * tileSize, (r + 1) * tileSize };
					gridNodeIds[r][c] = graph.AddNode(NavMeshNode(minPos, maxPos));
				}
			}
		}

		constexpr int dr[4] = { -1, 1, 0, 0 };
		constexpr int dc[4] = { 0,0,-1,1 };

		for (int r = 0; r < rows; ++r) {
			for (int c = 0; c < cols; ++c) {
				NodeID currentID = gridNodeIds[r][c];
				if (currentID == GraphType::InvalidNodeId) continue;

				Vec2 currentCentre = graph.GetNode(currentID).GetCentre();

				for (int i = 0; i < 4; ++i) {
					int nr = r + dr[i];
					int nc = c + dc[i];
					if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;

					NodeID neighbourID = gridNodeIds[nr][nc];
					if (neighbourID == GraphType::InvalidNodeId) continue;

					Vec2 neighbourCentre = graph.GetNode(neighbourID).GetCentre();
					float distance = (neighbourCentre - currentCentre).Length();
					graph.AddEdge(currentID, NavMeshEdge(distance), neighbourID);
				}
			}
		}
	}

	NavMesh::NodeID NavMesh::PointInsideNode(Vec2 point) const {
		const auto& nodes = graph.GetNodes();
		if (nodes.empty()) return GraphType::InvalidNodeId;

		for (NodeID i = 0; i < static_cast<NodeID>(nodes.size()); ++i) {
			if (nodes[i].Contains(point)) {
				return i;
			}
		}

		NodeID closestId = GraphType::InvalidNodeId;
		float bestDistanceSq = std::numeric_limits<float>::max();

		for (NodeID i = 0; i < static_cast<NodeID>(nodes.size()); ++i) {
			float distanceSq = (nodes[i].GetCentre() - point).LengthSq();
			if (distanceSq < bestDistanceSq) {
				bestDistanceSq = distanceSq;
				closestId = i;
			}
		}
		return closestId;


		return GraphType::InvalidNodeId;
	}

	std::vector<Vec2> NavMesh::GetAStarPath(Vec2 from, Vec2 to) const {
		std::vector<Vec2> result;

		NodeID fromNode = PointInsideNode(from);
		NodeID toNode = PointInsideNode(to);

		if (fromNode == GraphType::InvalidNodeId || toNode == GraphType::InvalidNodeId) {
			return result;
		}
		if (fromNode == toNode) {
			result.push_back(from);
			result.push_back(to);
			return result;
		}

		const size_t nodeCount = graph.NodeCount();
		const float infinity = std::numeric_limits<float>::max();

		std::vector<float> gScore(nodeCount, infinity);
		std::vector<float> fScore(nodeCount, infinity);
		std::vector<NodeID> previous(nodeCount, GraphType::InvalidNodeId);

		using QueueElement = std::pair<float, NodeID>;
		std::priority_queue<QueueElement, std::vector<QueueElement>, std::greater<QueueElement>> openSet;

		Vec2 goalCentre = graph.GetNode(toNode).GetCentre();

		gScore[fromNode] = 0.0f;
		fScore[fromNode] = (goalCentre - graph.GetNode(fromNode).GetCentre()).Length();
		openSet.push({ fScore[fromNode], fromNode });

		while (!openSet.empty()) {
			auto [currentF, current] = openSet.top();
			openSet.pop();

			if (current == toNode) break;
			if (currentF > fScore[current]) continue;

			for (const auto& entry : graph.GetEdges(current)) {
				NodeID neighbour = entry.target;
				float tentativeG = gScore[current] + entry.edge.Cost;

				if (tentativeG < gScore[neighbour]) {
					gScore[neighbour] = tentativeG;
					float h = (goalCentre - graph.GetNode(neighbour).GetCentre()).Length();
					fScore[neighbour] = tentativeG + h;
					previous[neighbour] = current;
					openSet.push({ fScore[neighbour], neighbour });
				}
			}
		}

		if (previous[toNode] == GraphType::InvalidNodeId) {
			return result;
		}

		std::vector<NodeID> nodePath;
		NodeID cur = toNode;
		while (cur != GraphType::InvalidNodeId) {
			nodePath.push_back(cur);
			cur = previous[cur];
		}

		std::reverse(nodePath.begin(), nodePath.end());

		size_t startIndex = (nodePath.size() > 1) ? 1 : 0;
		for (size_t i = startIndex; i < nodePath.size(); ++i) {
			result.push_back(graph.GetNode(nodePath[i]).GetCentre());
		}

		if (!result.empty() && graph.GetNode(toNode).Contains(to) && (to - result.back()).LengthSq() > 4.0f) {
			result.push_back(to);
		}

		return result;
	}

	void NavMesh::DrawDebug(bool drawEdges) const {
		const auto& nodes = graph.GetNodes();
		for (NodeID i = 0; i < static_cast<NodeID>(nodes.size()); ++i) {
			const auto& node = nodes[i];
			DrawRectangleLines(static_cast<int>(node.Min.x), static_cast<int>(node.Min.y), static_cast<int>(node.Max.x - node.Min.x), static_cast<int>(node.Max.y - node.Min.y), Fade(SKYBLUE, 0.35F));

			if (drawEdges) {
				Vec2 start = node.GetCentre();
				for (const auto& entry : graph.GetEdges(i)) {
					Vec2 end = nodes[entry.target].GetCentre();
					DrawLine(static_cast<int>(start.x), static_cast<int>(start.y), static_cast<int>(end.x), static_cast<int>(end.y), Fade(GREEN, 0.25f));
				}
			}
		}
	}
}
