#include "multi_pass_solver.h"

using k_SPwLO::MultiPassSolver;

std::vector<k_SPwLO::Path> MultiPassSolver::findKShortestPaths(NodeID src_id, NodeID dst_id, int k, double theta) const
{
    checkInput(src_id, dst_id, k, theta, this->map);
    std::vector<Path> solution;
    Path shortest_path = DijkstraSolver::findPath(src_id, dst_id, this->map);
    if (shortest_path.empty()) {
        LOG(logging::warning) << "Can not find path from " << this->map.getInfoOfNode(src_id)
                              << " to " << this->map.getInfoOfNode(dst_id) << "!";
        return solution;
    } else if (k == 1) {
        solution.emplace_back(shortest_path);
        return solution;
    }
    solution.emplace_back(shortest_path);
    return solution;
}