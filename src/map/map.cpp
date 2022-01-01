#include "map.h"

using k_SPwLO::Map;

Map::Map(const std::string& map_file_path)
    : filtered_graph(graph, nodes_removed, edges_removed)
{
    vertex_finder = VertexFinder(0.001);
    std::vector<Edge> edges_to_add;
    std::vector<double> weights_of_edges;
    loadMapInfoFromFile(map_file_path, edges_to_add, weights_of_edges);
    graph = Graph(edges_to_add.begin(), edges_to_add.end(), weights_of_edges.begin(), node_id_to_pos.size());
    LOG(logging::info) << "存储于" << map_file_path << "的地图信息加载完成。";
}

k_SPwLO::Position Map::getNodePosFromID(NodeID node_id) const
{
    if (node_id_to_pos.count(node_id) == 1) {
        return node_id_to_pos.at(node_id);
    } else {
        return k_SPwLO::Position();
    }
}

double Map::getWeightOfEdge(NodeID src_node_id, NodeID dst_node_id) const
{
    auto [ed, is_exist] = boost::edge(src_node_id, dst_node_id, graph);
    if (is_exist) {
        return boost::get(boost::edge_weight_t(), graph, ed);
    } else {
        return -1.0;
    }
}

double Map::getWeightOfEdge(const Edge& edge) const
{
    return getWeightOfEdge(edge.first, edge.second);
}

double Map::getManhattanDistance(NodeID src_id, NodeID dst_id) const
{
    if (node_id_to_pos.count(src_id) == -1 || node_id_to_pos.count(dst_id) == -1) {
        return -1;
    }
    return getNodePosFromID(src_id).getManhattanDistance(getNodePosFromID(dst_id));
}

std::string Map::getInfoOfNode(NodeID node_id) const
{
    std::ostringstream info_of_node;
    Position pos = this->getNodePosFromID(node_id);
    info_of_node << "#" << node_id << "[x:" << round(pos.x * 100) / 100.0
                 << ",y:" << round(pos.y * 100) / 100.0 << "]";
    return info_of_node.str();
}

void Map::loadMapInfoFromFile(const std::string& map_file_path, std::vector<k_SPwLO::Edge>& edges_to_add,
    std::vector<double>& weights_of_edges)
{
    std::ifstream map_file(map_file_path);
    if (!map_file.good()) {
        LOG(logging::error) << "Unable to open map file " << map_file_path << "!!!";
        throw std::invalid_argument("Unable to open map file!!! ");
    }
    std::vector<std::string> buffer;
    std::string current_line;
    while (getline(map_file, current_line)) {
        if (!current_line.empty() && current_line[0] == '#') {
            continue;
        }
        buffer.emplace_back(current_line);
    }
    // 读取所有节点的坐标。
    for (const auto& line : buffer) {
        auto src_node_split = StringSplit::split(StringSplit::split(line, ":")[0], ",");
        if (src_node_split.size() < 2) {
            LOG(logging::error) << "Source node in " << line << " is invalid!!!";
            throw std::runtime_error("Source node invalid!!!");
        }
        NodeID node_id = node_id_to_pos.size();
        Position node_pos { std::stod(src_node_split[0]), std::stod(src_node_split[1]) };
        node_id_to_pos[node_id] = node_pos;
        vertex_finder.addNode(node_id, node_pos);
    }
    vertex_finder.buildRangeTree();
    if (vertex_finder.size() != node_id_to_pos.size()) {
        LOG(logging::error) << " Number of nodes in vertex_finder is " << vertex_finder.size()
                            << ", while map stores " << node_id_to_pos.size() << " nodes!!!";
        throw std::runtime_error("Inequality between number of nodes in vertex_finder and map!!!");
    }
    // 读取所有边的信息并根据Manhattan距离得到边的权重。
    for (const auto& line : buffer) {
        std::vector<std::string> line_split = StringSplit::split(line, ":");
        auto src_node_split = StringSplit::split(line_split[0], ",");
        Position src_node_pos { std::stod(src_node_split[0]), std::stod(src_node_split[1]) };
        NodeID src_node_id = vertex_finder.find(src_node_pos);
        auto dst_nodes_split = StringSplit::split(line_split[1], ";");
        for (const auto& dst_node_in_string : dst_nodes_split) {
            auto dst_nodes_split = StringSplit::split(dst_node_in_string, ",");
            if (dst_nodes_split.size() != 2) {
                LOG(logging::error) << "Destination node in " << line << " is invalid!!!";
                throw std::runtime_error("Destination node invalid!!!");
            }
            Position dst_node_pose { std::stod(dst_nodes_split[0]), std::stod(dst_nodes_split[1]) };
            NodeID dst_node_id = vertex_finder.find(dst_node_pose);
            if (dst_node_id == -1) {
                LOG(logging::error) << "Unable to find dst node " << dst_node_pose.toString() << " from " << line << "!!!";
                throw std::runtime_error("Unable to find dst node!!!");
            }
            edges_to_add.emplace_back(Edge(src_node_id, dst_node_id));
            weights_of_edges.emplace_back(src_node_pos.getManhattanDistance(dst_node_pose));
        }
    }
}