#pragma once

#include "../base_solver.h"

namespace k_spwlo {
class OnePassPlusSolver : public BaseSolver {
public:
    // 借用静态地图，可关闭反向距离下界以核对搜索行为。
    explicit OnePassPlusSolver(const MapInterface& map, bool use_bound = true)
        : BaseSolver(map, SolverType::ONE_PASS_PLUS), use_bound_(use_bound) {}
    // 返回满足查询约束的路径，耗尽时允许少于请求数量。
    Solution findKShortestPaths(const Query& query) override;

protected:
    // 只影响队列排序，不改变真实前缀代价。
    bool use_bound_;
};
}
