#pragma once

#include <algorithm>
#include <deque>
#include <map>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>

#include <boost/functional/hash.hpp>

#include "../map/map.h"
#include "constants.h"
#include "logger/Logging.h"

namespace k_SPwLO {
// 机器人路径数据结构，注意默认所有路径均为loopless。
struct Path {
    Path() = default;
    explicit Path(const std::deque<NodeID>& _nodes, const Map& map);
    Path(const Path& another)
        : nodes(another.nodes)
        , edge_to_weight(another.edge_to_weight)
        , cost(another.cost)
        , heuristic_cost(another.heuristic_cost)
        , seed(another.seed)
    {
    }
    // 得到路径中点的数量。
    size_t size() const { return this->nodes.size(); }
    // 判断此路径是否为空。
    bool empty() const { return this->nodes.empty(); }
    // 得到路径的cost。
    double getCost() const { return this->cost; }
    // 得到路径中最后一个节点的id，如果路径为空则返回-1。
    NodeID end() const;
    // 将路径信息以std::string形式返回以方便后续打印。
    std::string getInfoOfPath(const Map& map) const;
    // 判断此路径中是否有一个点。
    bool containsNode(NodeID node) const;
    // 判断此路径中是否有一条边edge。
    bool containsEdge(const Edge& edge) const { return this->edge_to_weight.count(edge) == 1; }
    // 将编号为node id的点加入路径末尾。
    void emplaceBack(NodeID node_id, const Map& map);
    // 尝试将编号为node id的点加入路径末尾生成一条新的路径。
    std::optional<Path> emplaceBackToGenerateNewPath(NodeID node_id, const Map& map) const;
    // 与另一条路径拼接，要求这条路径的终点与another的起点相同否则抛出异常。
    void append(const Path& another, const Map& map);
    // 设置这条路径的heuristic cost，不得小于自身的cost。
    void setHeuristicCost(double _heuristic_cost);
    // 计算与另一条曲线的相似度Sim(this, another)。
    inline double getSimilarity(const Path& another) const
    {
        if (another.getCost() < 0.001) {
            LOG(logging::warning) << "The cost of a path must be positive, but now it's "
                                  << another.getCost() << "!";
            return -1.0;
        } else {
            double overlap = 0.0;
            for (const auto& [edge, weight] : this->edge_to_weight) {
                if (another.containsEdge(edge)) {
                    overlap += weight;
                }
            }
            return overlap / another.getCost();
        }
    }
    // Check whether this < P_LO another(Lemma2).
    inline bool lessThanPLO(const Path& another, const std::vector<Path>& solution) const
    {
        // l_this < l_another and for any p in solution, Sim(this,p) <= Sim(another,p).
        if (this->cost < another.getCost()) {
            for (const auto& p : solution) {
                if (this->getSimilarity(p) > another.getSimilarity(p)) {
                    return false;
                }
            }
            return true;
        }
        return false;
    }
    // 比较两条路径的路径点是否相等。
    inline bool operator==(const Path& another) const
    {
        return this->nodes == another.nodes;
    }
    // 以路径的cost作为标准比较一条路径是否小于另一条。
    inline bool operator<(const Path& another) const
    {
        if (fabs(this->heuristic_cost - another.heuristic_cost) > DOUBLE_EPS) {
            return this->heuristic_cost < another.heuristic_cost;
        } else {
            return this->nodes < another.nodes;
        }
    }
    // 得到这条路径的索引。
    size_t getKey() const { return this->seed; }

    // 此路径中包含的路径点。
    std::deque<NodeID> nodes;
    // 从此路径中的边到这些边权重的映射，一般edge_to_weight.size() == nodes.size() - 1。
    std::map<Edge, double> edge_to_weight;
    // 机器人经过此路径的cost。
    double cost { 0.0 };
    // 预估机器人经过此路径最终到达终点的代价，不特殊设置的情况下与cost相同。
    double heuristic_cost { 0.0 };
    // 这条路径的哈希值，可以作为索引。
    size_t seed { 0 };
};
}