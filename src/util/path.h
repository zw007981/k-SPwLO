#pragma once

#include <algorithm>
#include <boost/functional/hash.hpp>
#include <deque>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

#include "../map/map_interface.h"
#include "constants.h"

namespace k_spwlo {
// 机器人路径数据结构，注意默认所有路径均为loopless。
struct Path {
    // 在当前地图上依次校验节点和边。
    explicit Path(const std::deque<NodeID>& nodes, const MapInterface& map);
    // 空路径表示不可达。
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
    // 拼接另一条路径，公共端点只保留一次。
    void append(const Path& another, const MapInterface& map);
    // 设置估计代价，不允许低于真实代价。
    void setHeuristicCost(double estimate);
    // 按候选行进顺序累加与已选路径共有的边权。
    double sharedWeight(const Path& accepted) const;
    // 计算与另一条曲线的相似度Sim(this, another)。
    double getSimilarity(const Path& another) const;
    // 仅比较代价与共享权重，末端由调用者检查。
    bool lessThanPLO(const Path& another, const std::vector<Path>& solution) const;
    // 比较两条路径的路径点是否相等。
    bool operator==(const Path& rhs) const { return nodes_ == rhs.nodes_; }
    // 以路径的cost作为标准比较一条路径是否小于另一条。
    bool operator<(const Path& rhs) const {
        return std::tie(heuristic_cost_, nodes_) < std::tie(rhs.heuristic_cost_, rhs.nodes_);
    }
    // 以路径的cost作为标准比较一条路径是否大于另一条。
    bool operator>(const Path& rhs) const { return rhs < *this; }
    // 此路径中包含的路径点。
    std::deque<NodeID> nodes_;
    // 有向边权索引，与节点序列同步更新。
    std::unordered_map<EdgeID, double, boost::hash<EdgeID>> edge_to_wgt_;
    // 机器人经过此路径的cost。
    double cost_{0.0};
    // 估计最终路径代价，默认为当前真实代价。
    double heuristic_cost_{0.0};

protected:
    // 记录已经通过的节点，追加和经由点拼接时常数期望查重。
    std::unordered_set<NodeID> visited_;
};
}
