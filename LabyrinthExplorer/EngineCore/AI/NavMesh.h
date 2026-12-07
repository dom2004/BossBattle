#pragma once
#include "SparseGraph.h"
#include "EngineCore/Math/Vec2.h"
#include "EngineCore/World/GridMap.h"
#include "raylib.h"
#include <vector>
#include <utility>

namespace EngineCore {
	struct NavMeshNode {
		Vec2 Min{ 0.0f, 0.0f };
		Vec2 Max{ 0.0f, 0.0f };
		Color Colour{ 40, 120, 200, 60 };

		NavMeshNode() = default;
		NavMeshNode(Vec2 min, Vec2 max, Color colour = {40, 120, 200, 60}) : Min(min), Max(max), Colour(colour) {}

		Vec2 GetCentre() const {
			return { (Min.x + Max.x) * 0.5f, (Min.y + Max.y) * 0.5f };
		}

		bool Contains(Vec2 point) const {
			return point.x >= Min.x && point.x <= Max.x && point.y >= Min.y && point.y <= Max.y;
		}
	};

	struct NavMeshEdge {
		float Cost = 1.0f;
		explicit NavMeshEdge(float cost = 1.0f) : Cost(cost) {}
	};

	class NavMesh {
	public:
		using GraphType = SparseGraph<NavMeshNode, NavMeshEdge>;
		using NodeID = GraphType::NodeID;

		GraphType graph;

		NavMesh() = default;

		void BuildFromGrid(const GridMap& map);

		std::vector<Vec2> GetAStarPath(Vec2 from, Vec2 to) const;
		std::vector<Vec2> GetDijkstraPath(Vec2 from, Vec2 to) const;

		NodeID PointInsideNode(Vec2 point) const;
		void DrawDebug(bool drawEdges = true) const;
	};
}
