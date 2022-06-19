#pragma once

#include <map>
#include <stdexcept>

#include <boost/graph/dijkstra_shortest_paths.hpp>

#include "../map/map_interface.h"
#include "../solver/a_star_solver.h"
#include "../util/path.h"

namespace k_SPwLO {
// Shortest path tree数据结构，有两种类型T_{s->n}, T_{n->t}。
class ShortestPathTree {
public:
    ShortestPathTree() = default;
    explicit ShortestPathTree(NodeID _root, bool _from_src, const MapInterface& _map)
        : root(_root)
        , from_src(_from_src)
        , map(_map)
    {
        LOG(INFO) << "开始构建ShortestPathTree。";
        buildShortestPathTree();
        // 在大地图中构建过程可能较为耗时，添加日志记录消耗的时间方便后续排查问题。
        LOG(INFO) << "ShortestPathTree构建完成。";
    }
    // 得到node对应的路径的cost，如那条路径不存在则返回-1。
    double getCostOfNode(NodeID node_id) const;
    // 得到node对应的路径，如果那条路径不存在则返回空。
    Path getPathOfNode(NodeID node_id) const;

private:
    // 构建shortest path tree。
    void buildShortestPathTree();

private:
    // 如果为true，构建T_{s->n}，如果为false，构建T_{n->t}。
    bool from_src;
    // 路径的起点s或终点t。
    NodeID root;
    // 用于求得路径的地图。
    const MapInterface& map;
    // 从节点n到从始于此节点到root的最短路径的映射。
    std::map<NodeID, Path> n_to_path;
};
}