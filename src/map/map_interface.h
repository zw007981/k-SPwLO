#pragma once

#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/filtered_graph.hpp>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../util/constants.h"

namespace k_spwlo {
using NodeID = int;
using EdgeID = std::pair<int, int>;
// 邻居编号与原始有向边权。
using WeightedNeighbors = std::vector<std::pair<NodeID, double>>;

// 节点数据结构。
struct Node {
    // 保存平面坐标。
    explicit Node(double x, double y) : x_(x), y_(y) {}
    // 缺省为原点。
    Node() = default;
    // 返回x坐标。
    double x() const { return x_; }
    // 返回y坐标。
    double y() const { return y_; }
    // 节点x坐标。
    double x_{0.0};
    // 节点y坐标。
    double y_{0.0};
};

// 地图接口类。
class MapInterface {
public:
    // 通过基类释放派生地图。
    virtual ~MapInterface() = default;
    // 从文件filename中读取地图信息。
    virtual void loadMapFromFile(const std::string&) {}
    // 原图编号必须覆盖 [0, getNumNodes())，过滤不改变编号。
    virtual size_t getNumNodes() const = 0;
    // 返回图中共有多少条边。
    virtual size_t getNumEdges() const = 0;
    // 判断编号为node id的点是否存在。
    virtual bool isNodeExist(NodeID node_id) const = 0;
    // 判断起始于src node终止于tgt node的边是否存在。
    virtual bool isEdgeExist(NodeID src_node, NodeID tgt_node) const = 0;
    // 尝试过滤指定节点，返回是否新增过滤。
    virtual bool removeNode(NodeID node_to_remove) = 0;
    // 尝试过滤有向边，返回是否新增过滤。
    virtual bool removeEdge(NodeID src_node, NodeID tgt_node) = 0;
    // 判断编号为node id的点是否已经被移除。
    virtual bool isNodeRemoved(NodeID node_id) const = 0;
    // 判断边src node -> tgt node是否已经被移除。
    virtual bool isEdgeRemoved(NodeID src_node, NodeID tgt_node) const = 0;
    // 先验数组下标范围，避免自定义地图返回稀疏编号。
    bool isNodeAvailable(NodeID node) const {
        return node >= 0 && static_cast<size_t>(node) < getNumNodes() && isNodeExist(node) &&
               !isNodeRemoved(node);
    }
    // 过滤任一端点也会使边不可通行。
    bool isEdgeAvailable(NodeID from, NodeID to) const {
        return isNodeAvailable(from) && isNodeAvailable(to) && isEdgeExist(from, to) &&
               !isEdgeRemoved(from, to);
    }
    // 在被删除后恢复点node to recover。
    virtual void recoverNode(NodeID node_to_recover) = 0;
    // 在被删除后恢复边src node -> tgt node。
    virtual void recoverEdge(NodeID src_node, NodeID tgt_node) = 0;
    // 返回起始于src node的所有边的终点。
    virtual std::vector<NodeID> getOutNodes(NodeID src_node) const = 0;
    // 按当前出邻接顺序填充邻居和权重，复用调用者的存储。
    virtual void getOutEdges(NodeID source, WeightedNeighbors& edges) const {
        const auto nodes = getOutNodes(source);
        edges.clear();
        edges.reserve(nodes.size());
        for (auto node : nodes) {
            if (!isNodeAvailable(node)) {
                throw std::invalid_argument("邻接含无效节点");
            }
            edges.emplace_back(node, getEdgeCost(source, node));
        }
    }
    // 返回终止于tgt node的所有边的起点。
    virtual std::vector<NodeID> getInNodes(NodeID tgt_node) const = 0;
    // 返回边src node -> tgt node的cost，边不存在则返回-1.0。
    virtual double getEdgeCost(NodeID src_node, NodeID tgt_node) const = 0;
    // 估计从src node到tgt node的启发式cost。
    virtual double estHeuristicCost(NodeID, NodeID) const { return 0.0; }
    // 查询原始坐标，纯拓扑地图可不提供空间信息。
    virtual Node getNodePosition(NodeID) const { throw std::logic_error("该地图不提供节点坐标"); }
    // 以string形式返回编号为node id的节点的信息。
    virtual std::string getNodeInfo(NodeID node_id) const { return std::to_string(node_id); }
    // 以string的形式返回多个节点的信息。
    template <typename T>
    std::string getNodesInfo(const T& nodes) const {
        std::ostringstream info;
        bool is_first_node = true;
        for (const auto& node : nodes) {
            if (!is_first_node) {
                info << " ";
            } else {
                is_first_node = false;
            }
            info << getNodeInfo(node) << ";";
        }
        return info.str();
    }
};

// 边数据结构。
struct Edge {
    // 保存有向边的权重。
    explicit Edge(double cost) : cost_(cost){};
    // 仅供图容器默认构造。
    Edge() = default;
    // 边的cost。
    double cost_{0.0};
};

using MapPtr = std::unique_ptr<MapInterface>;
using TopoGraph =
    boost::adjacency_list<boost::vecS, boost::vecS, boost::bidirectionalS, Node, Edge>;
using NodeInfo = boost::graph_traits<TopoGraph>::vertex_descriptor;
using EdgeInfo = boost::graph_traits<TopoGraph>::edge_descriptor;
using FilteredGraph =
    boost::filtered_graph<TopoGraph, boost::is_not_in_subset<boost::unordered_set<EdgeInfo>>,
                          boost::is_not_in_subset<boost::unordered_set<NodeInfo>>>;
}
