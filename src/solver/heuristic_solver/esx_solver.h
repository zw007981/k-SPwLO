#pragma once

#include "../../map/edge_filter.h"
#include "../../util/edge_with_prio.h"
#include "../base_solver.h"

namespace k_spwlo {
class ESXSolver : public BaseSolver {
public:
    // 借用静态地图。
    explicit ESXSolver(const MapInterface& map) : BaseSolver(map, SolverType::ESX) {}
    // 返回满足查询约束的路径，耗尽时允许少于请求数量。
    Solution findKShortestPaths(const Query& query) override;

protected:
    // 以局部最短路通过次数排序的边堆。
    using EdgeHeap = DAryHeap<EdgeWithPrio>;
    // 在本轮删边图上已确认不可删除的桥边。
    using ProtectedEdges = std::unordered_set<EdgeID, boost::hash<EdgeID>>;
    // 对新结果在当前图上建堆，统计局部搜索次数。
    static EdgeHeap BuildEdges(const Path& path, const EdgeFilter& graph, SearchStats& stats,
                               PointSearch& workspace);
    // 按结果顺序计算违规比，合格项用负一标记。返回是否全部通过。
    static bool ComputeOverlaps(const Path& candidate, const Solution& accepted, double theta,
                                std::vector<double>& ratios, SearchStats& stats);
    // 按违规比选择堆，跳过已禁边和桥边，消费堆顶并累计弹出数。
    // 无可选违规堆时返回空，桥边恢复后可沿用原候选的违规比。
    static std::optional<EdgeID> SelectEdge(const std::vector<double>& ratios,
                                            std::vector<EdgeHeap>& heaps, const EdgeFilter& graph,
                                            const ProtectedEdges& bridges, SearchStats& stats);
};
}
