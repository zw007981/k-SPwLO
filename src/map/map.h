#pragma once

#include <easylogging++.h>

#include <boost/functional/hash.hpp>
#include <unordered_map>

#include "map_interface.h"
#include "node_finder/node_finder.hpp"

namespace k_spwlo {
// 地图类。
class Map : public MapInterface {
public:
    // 过滤视图借用本对象的图和集合。
    explicit Map()
        : filtered_graph_(cpl_graph_, filtered_edges_, filtered_nodes_), node_finder_(0.001){};
    // 禁止移动悬空视图。
    Map(Map&&) = delete;
    // 禁止复制引用旧图的视图。
    Map(const Map&) = delete;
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
    // 返回节点原始坐标，编号越界时抛出异常。
    Node getNodePosition(NodeID node_id) const override;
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
    // 端点对直接定位原图边，过滤状态和邻接顺序仍由原图维护。
    std::unordered_map<EdgeID, EdgeInfo, boost::hash<EdgeID>> edge_index_;
    // 移除的点。
    boost::unordered_set<NodeInfo> filtered_nodes_;
    // 移除的边。
    boost::unordered_set<EdgeInfo> filtered_edges_;
    // 依赖前面已构造的过滤集合，不允许浅移动。
    FilteredGraph filtered_graph_;
    // 任意一条边不满足曼哈顿下界就退回零启发。
    bool metric_ = true;
    // 用于寻找图中节点ID的NodeFinder。
    custom_finder::NodeFinder<Node> node_finder_;
};
}
