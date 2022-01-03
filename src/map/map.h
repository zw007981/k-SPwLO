#pragma once

#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "../util/logger/Logging.h"
#include "../util/position.h"
#include "../util/string_split.h"
#include "map_component.h"
#include "vertex_finder/vertex_finder.h"

namespace k_SPwLO {
// 地图数据结构。
class Map {
public:
    // 从map_file_path读取地图文件以初始化地图。
    explicit Map(const std::string& map_file_path);
    // 根据节点的编号得到节点的坐标，如果此节点不存在会返回默认值。
    Position getNodePosFromID(NodeID node_id) const;
    // 得到起始于src_node_id终止于dst_node_id的边的weight，如这样的边不存在则返回-1.0。
    double getWeightOfEdge(NodeID src_node_id, NodeID dst_node_id) const;
    // 得到一条边edge的weight，如果这条边不存在则返回-1.0。
    double getWeightOfEdge(const Edge& edge) const;
    // 计算src id和dst id之间的曼哈顿距离，若其中有一个点不合法则返回-1。
    double getManhattanDistance(NodeID src_id, NodeID dst_id) const;
    // 将节点信息以std::string形式返回以方便后续打印。
    std::string getInfoOfNode(NodeID node_id) const;

private:
    // 从本地文件加载地图信息，将边的信息存储于edges_to_add中，将边的权重存储于weights_of_edges中。
    void loadMapInfoFromFile(const std::string& map_file_path, std::vector<Edge>& edges_to_add,
        std::vector<double>& weights_of_edges);

public:
    // 地图的拓扑结构。
    Graph graph;
    // 在graph的基础上删除了若干点和若干边的地图。
    FilteredGraph filtered_graph;
    // 被删除的点。
    boost::unordered_set<NodeDscrptr> nodes_removed;
    // 被删除的边。
    boost::unordered_set<EdgeDscrptr> edges_removed;

private:
    // 从节点ID到节点坐标的映射。
    std::map<NodeID, Position> node_id_to_pos;
    // 节点搜寻器，用于根据节点的位置搜索得到节点的编号。
    VertexFinder vertex_finder;
};
}