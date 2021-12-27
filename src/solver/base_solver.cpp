#include "base_solver.h"

using k_SPwLO::BaseSolver;

void BaseSolver::checkInput(NodeID src_id, NodeID dst_id, int k, double theta, const Map& map) const
{
    if (src_id < 0 || src_id >= boost::num_vertices(map.graph)) {
        LOG(logging::error) << "Src node " << src_id << " invalid!!!";
        throw std::invalid_argument("Src node invalid!!!");
    }
    if (dst_id < 0 || dst_id >= boost::num_vertices(map.graph)) {
        LOG(logging::error) << "Dst node " << dst_id << " invalid!!!";
        throw std::invalid_argument("Dst node invalid!!!");
    }
    if (k <= 0) {
        LOG(logging::error) << "K " << k << " invalid!!!";
        throw std::invalid_argument("K invalid!!!");
    }
    if (theta <= 0.0) {
        LOG(logging::error) << "Theta " << theta << " must be larger than 0.0!!!";
        throw std::invalid_argument("Theta invalid!!!");
    }
}