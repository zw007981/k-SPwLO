#include "base_solver.h"

using k_SPwLO::BaseSolver;

void BaseSolver::checkInput(NodeID src_node, NodeID tgt_node, int k, double theta, const MapInterface& map) const
{
    if (!map.isNodeExist(src_node)) {
        LOG(ERROR) << "Src node " << src_node << " invalid!!!";
        throw std::invalid_argument("Src node invalid!!!");
    }
    if (!map.isNodeExist(tgt_node)) {
        LOG(ERROR) << "Tgt node " << tgt_node << " invalid!!!";
        throw std::invalid_argument("Tgt node invalid!!!");
    }
    if (k <= 0) {
        LOG(ERROR) << "K " << k << " invalid!!!";
        throw std::invalid_argument("K invalid!!!");
    }
    if (theta <= 0.0) {
        LOG(ERROR) << "Theta " << theta << " must be larger than 0.0!!!";
        throw std::invalid_argument("Theta invalid!!!");
    }
}

void BaseSolver::printInputInfo(NodeID src_node, NodeID tgt_node, int k, double theta, const MapInterface& map) const
{
    LOG(INFO) << "k_SPwLO query: "
              << "source node " << map.getNodeInfo(src_node)
              << " --> target node " << map.getNodeInfo(tgt_node)
              << ", k = " << k << ", similarity threshold theta = " << theta << ".";
}