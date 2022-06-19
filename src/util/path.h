#pragma once

#include <algorithm>
#include <deque>
#include <map>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>

#include <boost/functional/hash.hpp>

#include "../map/map_interface.h"
#include "constants.h"
#include "logger/easylogging++.h"

namespace k_SPwLO {
// 机器人路径数据结构，注意默认所有路径均为loopless。
struct Path {
    explicit Path(const std::deque<NodeID>& _nodes, const MapInterface& map);
    Path() = default;
    // 得到路径中点的数量。
    size_t size() const { return nodes_.size(); }
    // 判断此路径是否为空。
    bool empty() const { return nodes_.empty(); }
    // 得到路径的cost。
    double getCost() const { return cost_; }
    // 得到路径中最后一个节点的id，如果路径为空则返回-1。
    NodeID back() const;
    // 将路径信息以std::string形式返回以方便后续打印。
    std::string getInfoOfPath(const MapInterface& map) const;
    // 判断此路径中是否有一个点。
    bool containsNode(NodeID node) const;
    // 判断此路径中是否有一条边edge。
    bool containsEdge(const EdgeID& edge) const;
    // 将编号为node id的点加入路径末尾。
    void emplaceBack(NodeID node_id, const MapInterface& map);
    // 尝试将编号为node id的点加入路径末尾生成一条新的路径。
    std::optional<Path> emplaceBackToGenerateNewPath(NodeID node_id, const MapInterface& map) const;
    // 与另一条路径拼接，要求这条路径的终点与another的起点相同否则抛出异常。
    void append(const Path& another, const MapInterface& map);
    // 设置这条路径的heuristic cost，不得小于自身的cost。
    void setHeuristicCost(double _heuristic_cost);
    // 计算与另一条曲线的相似度Sim(this, another)。
    double getSimilarity(const Path& another) const;
    // Check whether this < P_LO another(Lemma2).
    bool lessThanPLO(const Path& another, const std::vector<Path>& solution) const;
    // 比较两条路径的路径点是否相等。
    bool operator==(const Path& rhs) const
    {
        return nodes_ == rhs.nodes_;
    }
    // 以路径的cost作为标准比较一条路径是否小于另一条。
    bool operator<(const Path& rhs) const
    {
        if (fabs(heuristic_cost_ - rhs.heuristic_cost_) > DOUBLE_EPS) {
            return heuristic_cost_ < rhs.heuristic_cost_;
        } else {
            return nodes_ < rhs.nodes_;
        }
    }
    // 以路径的cost作为标准比较一条路径是否大于另一条。
    bool operator>(const Path& rhs) const
    {
        if (fabs(heuristic_cost_ - rhs.heuristic_cost_) > DOUBLE_EPS) {
            return heuristic_cost_ > rhs.heuristic_cost_;
        } else {
            return nodes_ > rhs.nodes_;
        }
    }

    // 此路径中包含的路径点。
    std::deque<NodeID> nodes_;
    // 从此路径中的边到这些边权重的映射，一般edge_to_wgt_.size() == nodes_.size() - 1。
    std::map<EdgeID, double> edge_to_wgt_;
    // 机器人经过此路径的cost。
    double cost_ { 0.0 };
    // 预估机器人经过此路径最终到达终点的代价，不特殊设置的情况下与cost相同。
    double heuristic_cost_ { 0.0 };
};
}