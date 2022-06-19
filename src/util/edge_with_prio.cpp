#include "edge_with_prio.h"

using k_SPwLO::EdgeWithPrio;

void EdgeWithPrio::calPriority(const MapInterface& map)
{
    // Given an edge e(a,b) on some path p in P_LO.
    std::set<Path> p_s;
    // E_inc(a): the set of all incoming edges e(n_i,a) to a from node n_i in N\{b}.
    auto inc_a = std::set<NodeID>();
    for (const NodeID& src_node : map.getInNodes(e.first)) {
        if (src_node != e.second) {
            inc_a.insert(src_node);
        }
    }
    // E_out(b): the set of all outgoing edges e(b,n_j) from b to some node n_j in N\{a}.
    auto out_b = std::set<NodeID>();
    for (const NodeID& tgt_node : map.getOutNodes(e.second)) {
        if (tgt_node != e.first) {
            out_b.insert(tgt_node);
        }
    }
    // The shortest path from every n_i in E_inc(a) to n_j in E_out(b).
    for (const NodeID& src_node : inc_a) {
        for (const NodeID& tgt_node : out_b) {
            auto path = Path { AStarSolver::findPath(src_node, tgt_node, map), map };
            if (!path.empty()) {
                p_s.insert(std::move(path));
            }
        }
    }
    for (const auto& path : p_s) {
        // p_s': all paths p in p_s that cross edge e.
        if (path.containsEdge(this->e)) {
            // prio(e): a priority to edge, which is set to |p_s'|.
            this->prio++;
        }
    }
}