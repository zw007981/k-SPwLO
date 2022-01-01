#pragma once

#include "../container/min_priority_queue.hpp"
#include "Dijkstra_solver.h"
#include "base_solver.h"

namespace k_SPwLO {
// 基于OnePassPlus算法的求解器。
class OnePassPlusSolver : public BaseSolver {
public:
    explicit OnePassPlusSolver(const Map& _map, bool _use_heuristic_cost = true)
        : map(_map)
        , use_heuristic_cost(_use_heuristic_cost)
    {
        this->type = SolverType::ONE_PASS_PLUS;
        LOG(logging::info) << "基于OnePassPlus算法的求解器初始化完成。";
    }
    // 基于OnePassPlus算法寻找至多k条起始于src id，终止于dst id且互相之间相似度小于theta的路径。
    std::vector<Path> findKShortestPaths(NodeID src_id, NodeID dst_id, int k, double theta) override;

private:
    // 尝试找到一条与solution中路径的相似度小于theta的路径，如果能找到则将其加入solution中。
    void tryToAddAlternativePath(NodeID src_id, NodeID dst_id, double theta, std::vector<Path>& solution);
    // 检查new path是否符合Lemma1，即与已有solution的相似度必须小于theta。
    bool checkLemma1(const Path& new_path, const std::vector<Path>& solution, double theta) const;
    // 检查new path是否符合Lemma2，即存在p_c < new_path。
    bool checkLemma2(const Path& new_path, const std::vector<Path>& solution) const;

private:
    // 从queue中抛出最短的路径时是否使用heuristic cost代替cost。
    bool use_heuristic_cost { true };
    // 用于规划路径的地图。
    const Map& map;
    // 用于存储路径的min-priority queue。
    MinPriorityQueue<Path> queue;
    // 因为违法Lemma 1而被剪枝的路径。
    std::set<Path> paths_pruned_by_lemma1;
};
}