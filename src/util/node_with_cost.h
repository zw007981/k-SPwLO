#pragma once

#include <tuple>

#include "../map/map_interface.h"
#include "constants.h"

namespace k_spwlo {
// 节点和经过它的single-via path的权重组成的结构体。
struct NodeWithCost {
    // 使用节点ID和它的权重构造NodeWithCost。
    explicit NodeWithCost(NodeID node_id, double cost) : node_id_(node_id), cost_(cost) {}
    // 未赋值节点使用负一哨兵。
    NodeWithCost() = default;
    // 节点身份与估价无关。
    bool operator==(const NodeWithCost& rhs) const { return node_id_ == rhs.node_id_; }
    // 真实代价优先，同分按节点编号。
    bool operator>(const NodeWithCost& rhs) const {
        return std::tie(cost_, node_id_) > std::tie(rhs.cost_, rhs.node_id_);
    }
    // 节点ID。
    NodeID node_id_{-1};
    // 经过此节点的single-via path的权重。
    double cost_{-1.0};
};
}
