#pragma once

#include "../base_solver.h"

namespace k_spwlo {
class OnePassSolver : public BaseSolver {
public:
    // 默认枚举全部前缀。
    explicit OnePassSolver(const MapInterface& map)
        : BaseSolver(map, SolverType::ONE_PASS) {}
    // 返回满足查询约束的路径，耗尽时允许少于请求数量。
    Solution findKShortestPaths(const Query& query) override;
};
}
