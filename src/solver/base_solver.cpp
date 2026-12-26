#include "base_solver.h"

#include "a_star_solver.h"

namespace k_spwlo {
void BaseSolver::CheckInput(const Query& query, const MapInterface& map) {
    if (!map.isNodeAvailable(query.src_node) || !map.isNodeAvailable(query.tgt_node)) {
        throw std::invalid_argument("查询端点不存在或已移除");
    }
    if (query.k < 1 || !(query.theta > 0 && query.theta <= 1)) {
        throw std::invalid_argument("要求 k 为正整数且阈值属于 (0,1]");
    }
}

void BaseSolver::begin(const Query& query) {
    stats_ = {};
    CheckInput(query, map_);
}

Solution BaseSolver::initial(const Query& query) {
    begin(query);
    if (query.src_node == query.tgt_node) {
        return {Path({query.src_node}, map_)};
    }
    ++stats_.global_searches;
    auto nodes = AStarSolver::FindPath(query.src_node, query.tgt_node, map_);
    Solution result;
    if (!nodes.empty()) {
        result.reserve(std::min<size_t>(query.k, map_.getNumNodes()));
        result.emplace_back(nodes, map_);
    }
    return result;
}

bool BaseSolver::Accepts(const Path& path, const Solution& solution, double theta) {
    return std::all_of(solution.begin(), solution.end(),
                       [&](const Path& accepted) { return Accepts(path, accepted, theta); });
}

bool BaseSolver::Accepts(const Path& path, const Path& accepted, double theta) {
    return WithinLimit(path.sharedWeight(accepted), accepted.getCost(), theta);
}

bool BaseSolver::Dominates(const Path& left, const Path& right, const Solution& solution) {
    return left.back() == right.back() && left.lessThanPLO(right, solution);
}
}
