#pragma once

#include <algorithm>
#include <boost/functional/hash.hpp>
#include <unordered_map>
#include <unordered_set>

#include "map_interface.h"

namespace k_spwlo {
// 查询私有的禁边视图，所有退出路径都自动丢弃本轮删除。
class EdgeFilter : public MapInterface {
public:
    // 每次查询独占视图，底图和已有过滤在视图生存期内保持不变。
    explicit EdgeFilter(const MapInterface& map) : map_(map) {}
    // 节点编号与原图一致。
    size_t getNumNodes() const override { return map_.getNumNodes(); }
    // 保留原图边数。
    size_t getNumEdges() const override { return map_.getNumEdges(); }
    // 原始节点存在性。
    bool isNodeExist(NodeID node) const override { return map_.isNodeExist(node); }
    // 原始有向边存在性。
    bool isEdgeExist(NodeID from, NodeID to) const override { return map_.isEdgeExist(from, to); }
    // 视图不能改动原图的节点过滤。
    bool removeNode(NodeID) override { throw std::logic_error("只支持禁边"); }
    // 禁止恢复原图节点。
    void recoverNode(NodeID) override { throw std::logic_error("只支持禁边"); }
    // 继承原图中的不可通行节点。
    bool isNodeRemoved(NodeID node) const override { return map_.isNodeRemoved(node); }
    // 只对可通行边新增禁用标记。
    bool removeEdge(NodeID from, NodeID to) override {
        if (!map_.isEdgeAvailable(from, to) || !disabled_.emplace(from, to).second) {
            return false;
        }
        adjacency_.erase(from);
        return true;
    }
    // 撤销本次试删，不会恢复原图的预过滤边。
    void recoverEdge(NodeID from, NodeID to) override {
        if (disabled_.erase({from, to})) {
            adjacency_.erase(from);
        }
    }
    // 两层过滤任意命中均视为已删除。
    bool isEdgeRemoved(NodeID from, NodeID to) const override {
        return disabled_.count({from, to}) || map_.isEdgeRemoved(from, to);
    }
    // 仅保留未禁用的出边终点。
    std::vector<NodeID> getOutNodes(NodeID from) const override {
        auto nodes = map_.getOutNodes(from);
        nodes.erase(std::remove_if(nodes.begin(), nodes.end(),
                                   [&](NodeID to) { return disabled_.count({from, to}); }),
                    nodes.end());
        return nodes;
    }
    // 只缓存本次查询实际读取的邻接，构造成功后再发布。
    void getOutEdges(NodeID source, WeightedNeighbors& edges) const override {
        if (const auto found = adjacency_.find(source); found != adjacency_.end()) {
            edges = found->second;
            return;
        }
        MapInterface::getOutEdges(source, edges);
        adjacency_.emplace(source, edges);
    }
    // 入边也必须过滤，避免优先级使用已删除的邻居。
    std::vector<NodeID> getInNodes(NodeID to) const override {
        auto nodes = map_.getInNodes(to);
        nodes.erase(std::remove_if(nodes.begin(), nodes.end(),
                                   [&](NodeID from) { return disabled_.count({from, to}); }),
                    nodes.end());
        return nodes;
    }
    // 禁边视图沿用原始坐标。
    Node getNodePosition(NodeID node) const override { return map_.getNodePosition(node); }
    // 禁边不改变原始代价。
    double getEdgeCost(NodeID from, NodeID to) const override { return map_.getEdgeCost(from, to); }
    // 删除边后原图一致启发仍是当前点对的下界。
    double estHeuristicCost(NodeID from, NodeID to) const override {
        return map_.estHeuristicCost(from, to);
    }

protected:
    // 调用方原图始终只读。
    const MapInterface& map_;
    // 视图独占，底图只读，删除和恢复均按起点失效。
    mutable std::unordered_map<NodeID, WeightedNeighbors> adjacency_;
    // 仅保存本次查询新增的过滤。
    std::unordered_set<EdgeID, boost::hash<EdgeID>> disabled_;
};
}
