#include "a_star_solver.h"

using k_SPwLO::AStarSolver;

// 用于判断double型数据两两之间的大小。
constexpr double DOUBLE_EPS = 0.001;

AStarSolver::Path AStarSolver::findPath(NodeID src_node, NodeID tgt_node, const MapInterface& map)
{
    if (!AStarSolver::isInputValid(src_node, tgt_node, map)) {
        return Path();
    }
    bool is_tgt_found = false;
    auto [predecessor_list, f_list, g_list, open_set, closed_set] = AStarSolver::createCont(map);
    open_set.push(src_node, 0.0);
    while (!open_set.empty()) {
        auto [node, _] = open_set.popAndReturn();
        if (node == tgt_node) {
            is_tgt_found = true;
            break;
        } else {
            closed_set.insert(node);
        }
        for (NodeID nbr : map.getOutNodes(node)) {
            if (closed_set.find(nbr) != closed_set.end()) {
                continue;
            } else {
                auto g = map.getEdgeCost(node, nbr) + g_list[node];
                if (!open_set.contains(nbr)) {
                    predecessor_list[nbr] = node;
                    f_list[nbr] = g + map.estHeuristicCost(nbr, tgt_node);
                    g_list[nbr] = g;
                    open_set.push<false>(nbr, f_list[nbr]);
                } else if (g + DOUBLE_EPS < g_list[nbr]) {
                    predecessor_list[nbr] = node;
                    f_list[nbr] -= (g_list[nbr] - g);
                    g_list[nbr] = g;
                }
            }
        }
    }
    return AStarSolver::assemblePath(tgt_node, is_tgt_found, predecessor_list);
}

AStarSolver::Path AStarSolver::assemblePath(NodeID tgt_node, bool is_tgt_found,
    const PredecessorList& predecessor_list)
{
    auto path = Path();
    if (is_tgt_found) {
        for (NodeID node = tgt_node;; node = predecessor_list[node]) {
            path.push_front(node);
            if (predecessor_list[node] == -1) {
                break;
            }
        }
    }
    return path;
}