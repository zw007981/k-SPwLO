#include "edge_with_prio.h"

using k_SPwLO::EdgeWithPrio;

void EdgeWithPrio::calPriority(const MapInterface& map)
{
    // Given an edge e(a,b) on some path p in P_LO.
    std::set<Path> p_s;
    // E_inc(a): the set of all incoming edges e(n_i,a) to a from node n_i in N\{b}.
    for (const auto& src_id : map.getInNodes(e.first)) {
        if (src_id == e.second) {
            continue;
        }
        // E_out(b): the set of all outgoing edges e(b,n_j) from b to some node n_j in N\{a}.
        for (const auto dst_id : map.getOutNodes(e.second)) {
            if (dst_id == e.first) {
                continue;
            }
            // The shortest path from every n_i in E_inc(a) to n_j in E_out(b).
            Path p = Path { AStarSolver::findPath(src_id, dst_id, map), map };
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