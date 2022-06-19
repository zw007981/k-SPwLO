#pragma once

#include "../util/logger/easylogging++.h"
#include "map_interface.h"
#include "node_finder/node_finder.hpp"

namespace k_SPwLO {
// 地图类。
class Map : public MapInterface {
public:
    explicit Map()
        : filtered_graph_(cpl_graph_, filtered_edges_, filtered_nodes_)
        , node_finder_(0.001) {};
    // 从文件filename中读取地图信息。
    void loadMapFromFile(const std::string& filename) override;
    // 返回图中共有多少个点。
    size_t getNumNodes() const override { return boost::num_vertices(cpl_graph_); }
    // 返回图中共有多少条边。
    size_t getNumEdges() const override { return boost::num_edges(cpl_graph_); }
    // 判断编号为node id的点是否存在。
    bool isNodeExist(NodeID node_id) const override;
    // 判断起始于src node终止于tgt node的边是否存在。
    bool isEdgeExist(NodeID src_node, NodeID tgt_node) const override;
    // 从地图中移除点node to remove。
    bool removeNode(NodeID node_to_remove) override;
    // 从地图中移除边src node -> tgt node。
    bool removeEdge(NodeID src_node, NodeID tgt_node) override;
    // 判断编号为node id的点是否已经被移除。
    bool isNodeRemoved(NodeID node_id) const override;
    // 判断边src node -> tgt node是否已经被移除。
    bool isEdgeRemoved(NodeID src_node, NodeID tgt_node) const override;
    // 在被删除后恢复点node to recover。
    void recoverNode(NodeID node_to_recover) override;
    // 在被删除后恢复边src node -> tgt node。
    void recoverEdge(NodeID src_node, NodeID tgt_node) override;
    // 返回起始于src node的所有边的终点。
    std::vector<NodeID> getOutNodes(NodeID src_node) const override;
    // 返回终止于tgt node的所有边的起点。
    std::vector<NodeID> getInNodes(NodeID tgt_node) const override;
    // 返回边src node -> tgt node的cost，边不存在则返回-1.0。
    double getEdgeCost(NodeID src_node, NodeID tgt_node) const override;
    // 估计从src node到tgt node的启发式cost。
    double estHeuristicCost(NodeID src_node, NodeID tgt_node) const override;
    // 以string形式返回编号为node id的节点的信息。
    std::string getNodeInfo(NodeID node_id) const override;

protected:
    // 向地图中添加点。
    void addNode(double x, double y);
    // 向地图中添加边。
    void addEdge(NodeID src_node, NodeID tgt_node, double cost);

protected:
    // 完整地图。
    TopoGraph cpl_graph_;
    // 移除了部分点和边的地图，主要用于路径规划。
    FilteredGraph filtered_graph_;
    // 移除的点。
    boost::unordered_set<NodeInfo> filtered_nodes_;
    // 移除的边。
    boost::unordered_set<EdgeInfo> filtered_edges_;
    // 用于寻找图中节点ID的NodeFinder。
    custom_finder::NodeFinder<Node> node_finder_;
};
}