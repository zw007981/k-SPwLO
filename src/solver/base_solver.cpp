#include "base_solver.h"

using k_SPwLO::BaseSolver;

void BaseSolver::checkInput(NodeID src_id, NodeID dst_id, int k, double theta, const MapInterface& map) const
{
    if (!map.isNodeExist(src_id)) {
        LOG(ERROR) << "Src node " << src_id << " invalid!!!";
        throw std::invalid_argument("Src node invalid!!!");
    }
    if (!map.isNodeExist(dst_id)) {
        LOG(ERROR) << "Dst node " << dst_id << " invalid!!!";
        throw std::invalid_argument("Dst node invalid!!!");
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

void BaseSolver::printInputInfo(NodeID src_id, NodeID dst_id, int k, double theta, const MapInterface& map) const
{
    std::ostringstream info_to_print;
    info_to_print << "求解器输入：起点" << map.getNodeInfo(src_id) << "-->终点" << map.getNodeInfo(dst_id)
                  << "，k = " << k << "，similarity threshold theta = " << theta << "。";
    LOG(INFO) << info_to_print.str();
}