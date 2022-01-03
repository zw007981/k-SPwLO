#pragma once

#include "../../util/position.h"
#include "../map_component.h"
#include "range_tree.h"

namespace k_SPwLO {
// 主要用于根据节点的位置得到节点的ID。
class VertexFinder {
    using MapRangeTree = RangeTree::RangeTree<double, int>;
    using RangeTreePoint = RangeTree::Point<double, int>;

public:
    VertexFinder() = default;
    explicit VertexFinder(double _epsilon)
        : x_eps(_epsilon)
        , y_eps(_epsilon)
    {
    }
    explicit VertexFinder(double _x_eps, double _y_eps)
        : x_eps(_x_eps)
        , y_eps(_y_eps)
    {
    }
    // 记录编号为node_id，所处坐标为node_pos的节点。
    void addNode(NodeID node_id, const Position& node_pos);
    // 添加完所有节点后构建range tree，这是后续能根据节点位置搜索得到ID的必要条件。
    void buildRangeTree();
    // 返回存储有多少个节点。
    [[nodiscard]] int size() const;
    // 根据节点坐标得到节点的ID，如此节点无法找到则返回-1。
    [[nodiscard]] NodeID find(const Position& node_pos) const;
    // 找到result中距离node最近的一个点。
    static RangeTreePoint findNearestPoint(const std::vector<RangeTreePoint>& result, const Position& node);

private:
    // x方向上允许的误差。
    double x_eps { 0.001 };
    // y方向上允许的误差。
    double y_eps { 0.001 };
    // Range tree是否构造完毕。
    bool is_range_tree_build { false };
    // 存储的节点。
    std::vector<RangeTreePoint> m_map_range_tree_points;
    // 构建的Range tree。
    std::shared_ptr<MapRangeTree> m_range_tree_ptr;
};
}
