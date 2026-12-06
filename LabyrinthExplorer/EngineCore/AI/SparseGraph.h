#pragma once
#include <vector>
#include <utility>
#include <cstddef>

namespace EngineCore {
	template <typename TNode, typename TEdge>
	class SparseGraph {
	public:
		using NodeID = int;
		static constexpr NodeID InvalidNodeId = -1;

		struct EdgeEntry {
			TEdge edge;
			NodeID target;
		};

		void Clear() {
			m_Nodes.clear();
			m_Adjacency.clear();
		}

		NodeID AddNode(const TNode& node) {
			NodeID id = static_cast<NodeID>(m_Nodes.size());
			m_Nodes.push_back(node);
			m_Adjacency.emplace_back();
			return id;
		}
		void AddEdge(NodeID from, const TEdge& edge, NodeID to) {
			if (from < 0 || from >= static_cast<NodeID>(m_Nodes.size()) || to < 0 || to >= static_cast<NodeID>(m_Nodes.size())) {
				return;
			}
			m_Adjacency[from].push_back({ edge,to });
		}

		const TNode& GetNode(NodeID id) const { return m_Nodes[id]; }
		TNode& GetNode(NodeID id) { return m_Nodes[id]; }

		const std::vector<TNode>& GetNodes() const { return m_Nodes; }
		size_t NodeCount() const { return m_Nodes.size(); }

		const std::vector<EdgeEntry>& GetEdges(NodeID id) const {
			return m_Adjacency[id];
		}

	private:
		std::vector<TNode> m_Nodes;
		std::vector<std::vector<EdgeEntry>> m_Adjacency;
	};
}
