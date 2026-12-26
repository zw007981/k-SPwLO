#pragma once

#include "../base_solver.h"

namespace k_spwlo {
class OnePassSolver : public BaseSolver {
public:
    // 默认枚举全部前缀，可选过滤无法到达终点的节点。
    explicit OnePassSolver(const MapInterface& map, bool filter_unreachable = false)
        : BaseSolver(map, SolverType::ONE_PASS), filter_unreachable_(filter_unreachable) {}
    // 返回满足查询约束的路径，耗尽时允许少于请求数量。
    Solution findKShortestPaths(const Query& query) override;

protected:
    // 仅在显式开启时增加一次反向连通性遍历。
    bool filter_unreachable_;
};
}
