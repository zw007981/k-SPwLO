#pragma once

#include <memory>

#include "../container/min_priority_queue.hpp"
#include "../container/shortest_path_tree.h"
#include "../utils/logger/Logging.h"
#include "../utils/node_with_cost.h"
#include "Dijkstra_solver.h"
#include "base_solver.h"

namespace k_SPwLO {
class SVPPlusSolver : public BaseSolver {
public:
    explicit SVPPlusSolver(const Map& _map)
        : map(_map)
    {
        this->type = SolverType::SVP_PLUS;
        LOG(logging::info) << "基于SVP_Plus算法的求解器初始化完成。";
    }
    // 基于SVP_Plus算法寻找至多k条起始于src id，终止于dst id且互相之间相似度小于theta的路径。
    std::vector<Path> findKShortestPaths(NodeID src_id, NodeID dst_id, int k, double theta) override;

private:
    // Line#5: Q.push(<n, d(s,n)+d(n,t)>).
    void updateQueue(const ShortestPathTree& tree_from_src, const ShortestPathTree& tree_to_dst);

private:
    // 用于规划路径的地图。
    const Map& map;
    // 用于存储节点的min-priority queue。
    MinPriorityQueue<NodeWithCost> queue;
};
}