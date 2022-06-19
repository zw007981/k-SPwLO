#include "base_solver.h"

using k_SPwLO::BaseSolver;

void BaseSolver::checkInput(NodeID src_node, NodeID tgt_node, int k, double theta, const MapInterface& map)
{
    if (!map.isNodeExist(src_node)) {
        LOG(ERROR) << "Source node = " << src_node << " is invalid!!!";
        throw std::invalid_argument("Source node invalid!!!");
    }
    if (!map.isNodeExist(tgt_node)) {
        LOG(ERROR) << "Target node = " << tgt_node << " is invalid!!!";
        throw std::invalid_argument("Target node invalid!!!");
    }
    if (k <= 0) {
        LOG(ERROR) << "K = " << k << " is invalid!!!";
        throw std::invalid_argument("K invalid!!!");
    }
    if (theta <= 0.0) {
        LOG(ERROR) << "Theta = " << theta << " must be larger than 0.0!!!";
        throw std::invalid_argument("Theta invalid!!!");
    }
}

void BaseSolver::printInputInfo(NodeID src_node, NodeID tgt_node, int k, double theta, const MapInterface& map)
{
    LOG(INFO) << "k_SPwLO query: " << std::setprecision(3)
              << "source node " << map.getNodeInfo(src_node)
              << " --> target node " << map.getNodeInfo(tgt_node)
              << ", k = " << k << ", similarity threshold theta = " << theta << ".";
}

bool BaseSolver::checkLemma2(const Path& path, const Solution& solution, double theta)
{
    for (const auto& p_i : solution) {
        if (!BaseSolver::checkLemma2(path, p_i, theta)) {
            return false;
        }
    }
    return true;
}

bool BaseSolver::checkLemma2(const Path& path, const Path& newly_rec_path, double theta)
{
    return path.getSimilarity(newly_rec_path) < theta;
}

bool BaseSolver::checkLemma3(const Path& lhs, const Path& rhs, const Solution& solution)
{
    return lhs.lessThanPLO(rhs, solution);
}