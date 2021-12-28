#include "Dijkstra_solver.h"

using k_SPwLO::DijkstraSolver;

k_SPwLO::Path DijkstraSolver::findPath(NodeID src_id, NodeID dst_id, const Map& map)
{
    if (src_id < 0 || src_id >= boost::num_vertices(map.graph) || dst_id < 0
        || dst_id >= boost::num_vertices(map.graph)) {
        LOG(logging::error) << "Src node " << map.getInfoOfNode(src_id) << " and dst node "
                            << map.getInfoOfNode(dst_id) << " must be valid!!!";
        throw std::invalid_argument("Src node and dst node must be valid!!!");
    }
    std::deque<NodeID> path_nodes;
    // 存储地图中各节点的父节点。
    std::vector<NodeID> predecessors(boost::num_vertices(map.graph));
    // 存储地图中各节点到起始点的距离。
    std::vector<double> distances(boost::num_vertices(map.graph));
    // 启用Dijkstra's algorithm。
    boost::dijkstra_shortest_paths(map.graph, boost::vertex(src_id, map.graph),
        boost::predecessor_map(&predecessors[0]).distance_map(&distances[0]));
    if (src_id == dst_id) {
        path_nodes.emplace_back(src_id);
    } else if (predecessors[dst_id] != dst_id) {
        // 如果终点的父节点即为它本身则无解。
        auto index_map = boost::get(boost::vertex_index, map.graph);
        auto src_vertex { boost::vertex(src_id, map.graph) }, dst_vertex { boost::vertex(dst_id, map.graph) };
        while (src_vertex != dst_vertex) {
            path_nodes.emplace_front(index_map[dst_vertex]);
            dst_vertex = predecessors[dst_vertex];
        }
        path_nodes.emplace_front(index_map[dst_vertex]);
    }
    return Path(path_nodes, map);
}