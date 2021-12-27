#pragma once

#include "Dijkstra_solver.h"
#include "base_solver.h"

namespace k_SPwLO {
class MultiPassSolver : public BaseSolver {
public:
    explicit MultiPassSolver(const Map& _map)
        : map(_map)
    {
        this->type = SolverType::MULTI_PASS;
        LOG(logging::info) << "基于MultiPass算法的求解器初始化完成。";
    }
    // 基于MultiPass算法寻找至多k条起始于src id，终止于dst id且互相之间相似度不大于theta的路径。
    std::vector<Path> findKShortestPaths(NodeID src_id, NodeID dst_id, int k, double theta) const override;

private:
    // 用于规划路径的地图。
    const Map& map;
};
}