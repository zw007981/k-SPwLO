#pragma once

#include "../map/map_component.h"
#include "constants.h"

namespace k_SPwLO {
// 节点和经过它的single-via path的权重组成的结构体。
struct NodeWithCost {
    NodeWithCost() = default;
    explicit NodeWithCost(NodeID _node_id, double _cost)
        : node_id(_node_id)
        , cost(_cost)
    {
    }
    NodeWithCost(const NodeWithCost& another)
        : node_id(another.node_id)
        , cost(another.cost)
    {
    }
    bool operator==(const NodeWithCost& another) const
    {
        return node_id == another.node_id;
    }
    bool operator<(const NodeWithCost& another) const
    {
        if (fabs(cost - another.cost) > DOUBLE_EPS) {
            return cost < another.cost;
        } else {
            return node_id < another.node_id;
        }
    }
    // 节点ID。
    NodeID node_id { -1 };
    // 经过此节点的single-via path的权重。
    double cost { -1.0 };
};
}