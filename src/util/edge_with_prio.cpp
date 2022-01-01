#include "edge_with_prio.h"

using k_SPwLO::EdgeWithPrio;

void EdgeWithPrio::calPriority(const Map& map)
{
    // Given an edge e(a,b) on some path p in P_LO.
    std::set<Path> p_s;
    // E_inc(a): the set of all incoming edges e(n_i,a) to a from node n_i in N\{b}.
    for (auto [e_i, e_end] = boost::in_edges(e.first, map.graph); e_i != e_end; ++e_i) {
        NodeID src_id = boost::source(*e_i, map.graph);
        if (src_id == e.second) {
            continue;
        }
        // E_out(b): the set of all outgoing edges e(b,n_j) from b to some node n_j in N\{a}.
        for (auto [e_i_, e_end_] = boost::out_edges(e.second, map.graph); e_i_ != e_end_; ++e_i_) {
            NodeID dst_id = boost::target(*e_i_, map.graph);
            if (dst_id == e.first) {
                continue;
            }
            // The shortest path from every n_i in E_inc(a) to n_j in E_out(b).
            Path p = DijkstraSolver::findPath(src_id, dst_id, map);
            p_s.insert(std::move(p));
        }
    }
    for (const auto& path : p_s) {
        // p_s': all paths p in p_s that cross edge e.
        if (path.containsEdge(this->e) == true) {
            // prio(e): a priority to edge, which is set to |p_s'|.
            this->prio++;
        }
    }
}