#pragma once

#include <deque>
#include <functional>
#include <optional>
#include <tuple>

#include "../map/map_interface.h"

namespace k_spwlo {
// 点对搜索和整棵树共用松弛、降键与回溯。
struct ShortestPaths {
    // 拓扑可达但树未找到有限路径，反向时不能据此排除其他后缀。
    static constexpr NodeID OVERFLOW = -2;
    // 距离无穷时由链接标记区分不可达与溢出。
    std::vector<double> distance;
    // 正向记录前驱，反向记录后继，根为负一。
    std::vector<NodeID> parent;
    // 完整反向搜索的整数估价条件不因缩小后缀计算域而放宽。
    bool exact_sums = true;
    // 反向建树中用于精确重算的后缀访问次数。
    size_t suffix_steps = 0;
    // 非法或无路返回负一，仅目标本身溢出时抛错。
    double costOf(NodeID node) const;
    // 按搜索方向恢复指定节点对应的原图路径。
    std::deque<NodeID> trace(NodeID node, bool forward) const;
};

// 同一次查询内多次求有限点对路径，只复用容量，不复用旧图距离。
class PointSearch {
public:
    // 绑定节点编号固定、过滤状态可变的图。
    explicit PointSearch(const MapInterface& map);
    // 按当前过滤状态求有限最短路径，断路或仅有溢出路径返回空。
    std::deque<NodeID> findPath(NodeID source, NodeID target);
    // 实际启动的点对搜索次数。
    size_t searches() const { return searches_; }
    // 累计清理的访问节点数。
    size_t resetNodes() const { return reset_nodes_; }

protected:
    // 仅重置上次访问过的节点和未弹出的队列项。
    void reset();
    // 记录一次改善，保存真实代价以淘汰旧堆项。
    void enqueue(NodeID node, NodeID parent, double cost, double estimate);

protected:
    // 本次求解的动态过滤视图。
    const MapInterface& map_;
    // 当前搜索的距离与父链。
    ShortestPaths paths_;
    // 访问过的编号，每次搜索每个点至多登记一次。
    std::vector<NodeID> touched_;
    // 先比较估价和编号，最后使用真实代价区分同一节点的旧项。
    using Key = std::tuple<double, NodeID, double>;
    // 可清空而不释放容量的最小堆。
    std::vector<Key> queue_;
    // 重复使用带权出邻接的临时缓冲区。
    WeightedNeighbors neighbors_;
    // 实际执行的搜索次数。
    size_t searches_ = 0;
    // 清理的访问节点总数。
    size_t reset_nodes_ = 0;
};

class AStarSolver {
public:
    // 返回起点至终点的最短节点序列，无路返回空，仅溢出时抛错。
    static std::deque<NodeID> FindPath(NodeID source, NodeID target, const MapInterface& map);
    // 辅助搜索只需要可表示的路径，断路和仅溢出均不产生候选。
    static std::deque<NodeID> FindFinitePath(NodeID source, NodeID target, const MapInterface& map);
    // 指定目标时提前结束，只有正向点对搜索使用一致启发。
    // 非空的 domain 必须按全图编号标记本次允许访问的节点。
    static ShortestPaths Search(const MapInterface& map, NodeID root, bool forward,
                                std::optional<NodeID> target = std::nullopt,
                                const std::vector<bool>& domain = {});
};
}
