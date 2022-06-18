#pragma once

#include "../map/map_component.h"
#include "constants.h"

namespace k_SPwLO {
// 节点和经过它的single-via path的权重组成的结构体。
struct NodeWithCost {
    // 使用节点ID和它的权重构造NodeWithCost。
    explicit NodeWithCost(NodeID node_id, double cost)
        : node_id_(node_id)
        , cost_(cost)
    {
    }
    NodeWithCost() = default;

    bool operator==(const NodeWithCost& rhs) const
    {
        return node_id_ == rhs.node_id_;
    }
    bool operator>(const NodeWithCost& rhs) const
    {
        if (node_id_ == rhs.node_id_) {
            return false;
        } else if (std::abs(cost_ - rhs.cost_) > DOUBLE_EPS) {
            return cost_ > rhs.cost_;
        } else {
            return node_id_ > rhs.node_id_;
        }
    }

    // 节点ID。
    NodeID node_id_ { -1 };
    // 经过此节点的single-via path的权重。
    double cost_ { -1.0 };
};
}