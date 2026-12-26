#pragma once

#include "../base_solver.h"

namespace k_spwlo {
class SVPPlusSolver : public BaseSolver {
public:
    // 借用静态地图。
    explicit SVPPlusSolver(const MapInterface& map) : BaseSolver(map, SolverType::SVP_PLUS) {}
    // 返回满足查询约束的路径，耗尽时允许少于请求数量。
    Solution findKShortestPaths(const Query& query) override;
};
}
