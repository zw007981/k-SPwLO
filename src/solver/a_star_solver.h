#pragma once

#include <deque>
#include <tuple>
#include <unordered_set>
#include <vector>

#include "../container/priority_queue.hpp"
#include "../map/map_interface.h"

namespace k_SPwLO {
// 基于A*算法的路径规划求解器。
class AStarSolver {
    using OpenSet = PriQueue<NodeID, double>;
    using ClosedSet = std::unordered_set<NodeID>;
    using PredecessorList = std::vector<NodeID>;
    using ValList = std::vector<double>;
    using Path = std::deque<NodeID>;

public:
    // 在map中寻找一条起始于src node终止于tgt node的路径。
    static Path findPath(NodeID src_node, NodeID tgt_node, const MapInterface& map);

protected:
    // 对输入进行校验。
    static bool isInputValid(NodeID src_node, NodeID tgt_node, const MapInterface& map)
    {
        return (map.getNumNodes() > 0)
            && (map.isNodeExist(src_node) && !map.isNodeRemoved(src_node))
            && (map.isNodeExist(tgt_node) && !map.isNodeRemoved(tgt_node));
    }
    // 创建求解过程中需要的各种容器。
    static auto createCont(const MapInterface& map)
    {
        auto num_nodes = map.getNumNodes(), num_edges = map.getNumEdges();
        auto predecessor_list = PredecessorList(num_nodes, -1);
        auto f_list = ValList(num_nodes, 0.0), g_list = ValList(num_nodes, 0.0);
        auto open_set = createEmptyMinPriQueue<NodeID, double>(std::max((size_t)2,
            num_edges / num_nodes));
        auto closed_set = ClosedSet();
        return std::make_tuple(predecessor_list, f_list, g_list, open_set, closed_set);
    }
    // 在扩展完成后通过反向查找的方式得到路径。
    static Path assemblePath(NodeID tgt_node, bool is_tgt_found, const PredecessorList& predecessor_list);
};
}