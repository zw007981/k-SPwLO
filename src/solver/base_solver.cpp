#include "base_solver.h"

using k_SPwLO::BaseSolver;

void BaseSolver::checkInput(const Query& query, const MapInterface& map)
{
    if (!map.isNodeExist(query.src_node)) {
        LOG(ERROR) << "Source node = " << query.src_node << " is invalid!!!";
        throw std::invalid_argument("Source node invalid!!!");
    }
    if (!map.isNodeExist(query.tgt_node)) {
        LOG(ERROR) << "Target node = " << query.tgt_node << " is invalid!!!";
        throw std::invalid_argument("Target node invalid!!!");
    }
    if (query.k <= 0) {
        LOG(ERROR) << "K = " << query.k << " is invalid!!!";
        throw std::invalid_argument("K invalid!!!");
    }
    if (query.theta <= 0.0) {
        LOG(ERROR) << "Theta = " << query.theta << " must be larger than 0.0!!!";
        throw std::invalid_argument("Theta invalid!!!");
    }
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