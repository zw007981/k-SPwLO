#pragma once

#include "../solver/a_star_solver.h"
#include "../util/path.h"

namespace k_spwlo {
// 单次 Dijkstra 仅保存距离和链接，按需回溯。
class ShortestPathTree {
public:
    // 以指定节点为根，正向从源点出发，反向指向目标。
    ShortestPathTree(NodeID root, bool forward, const MapInterface& map);
    // 域须包含全部可行路径节点，下界仅适用于该域内的搜索。
    // 估价模式仍按原图中能通往目标的可通行边确定。
    ShortestPathTree(NodeID target, const MapInterface& map, const std::vector<bool>& domain);
    // 返回原图行进顺序的距离，无路返回负一，溢出抛错。
    double getCostOfNode(NodeID node) const;
    // 是否存在可表示的树路径，便于跳过不可用的经由点。
    bool hasFinitePath(NodeID node) const;
    // 正向树返回前驱，反向树返回后继，无链接返回负一。
    NodeID link(NodeID node) const;
    // 返回建树时重算后缀的访问步数。
    size_t suffixSteps() const { return tree_.suffix_steps; }
    // 用有限非负前缀估价，非法编号或无路返回负一。
    // 树路径溢出或无法证明前缀与后缀能精确相加时只取前缀。
    double lowerBound(NodeID node, double prefix) const;
    // 沿原图方向恢复路径，非法或不可达返回空。
    Path getPathOfNode(NodeID node) const;

protected:
    // 建树期间及读取路径时使用相同的静态地图。
    const MapInterface& map_;
    // 回溯方向。
    bool forward_;
    // 一次全图搜索的结果。
    ShortestPaths tree_;
};
}
