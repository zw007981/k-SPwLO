#include "map.h"

using k_SPwLO::Map;

void Map::loadMapFromFile(const std::string& filename)
{
    if (boost::num_vertices(cpl_graph_) > 0) {
        LOG(WARNING) << "Unable to reload map from file: " << filename
                     << ", cause map has already been constructed!";
        return;
    }
    auto map_file = std::ifstream(filename);
    if (!map_file.good()) {
        LOG(ERROR) << "Unable to open map file: " << filename << "!!!";
        throw std::runtime_error("Unable to open map file: " + filename + "!!!");
    }
    auto current_line = std::string();
    auto buffer = std::vector<std::string>();
    while (getline(map_file, current_line)) {
        if (current_line.empty() || current_line[0] == '#') {
            continue;
        }
        buffer.emplace_back(std::move(current_line));
    }
    if (buffer.empty()) {
        LOG(ERROR) << "Unable to get information from map file: " << filename << "!!!";
        throw std::runtime_error("Unable to get information from map file: " + filename + "!!!");
    }
    auto splitStr = [](const std::string& string_to_split, const std::string& delim) {
        std::string token;
        std::vector<std::string> result;
        size_t pos_start { 0 }, pos_end { 0 }, delim_len { delim.length() };
        while ((pos_end = string_to_split.find(delim, pos_start)) != std::string::npos) {
            token = string_to_split.substr(pos_start, pos_end - pos_start);
            pos_start = pos_end + delim_len;
            result.push_back(token);
        }
        result.push_back(string_to_split.substr(pos_start));
        return result;
    };
    auto calEdgeCost = [](const Node& src_node, const Node& tgt_node) {
        return std::abs(src_node.x() - tgt_node.x()) + std::abs(src_node.y() - tgt_node.y());
    };
    for (const auto& line : buffer) {
        auto node_str = splitStr(splitStr(line, ":")[0], ",");
        if (node_str.size() != 2) {
            LOG(ERROR) << "Node in " << line << " is invalid!!!";
            throw std::runtime_error("Node in " + line + " is invalid!!!");
        }
        auto node = Node(std::stod(node_str[0]), std::stod(node_str[1]));
        auto node_id = boost::add_vertex(node, cpl_graph_);
        node_finder_.addNode(node_id, node);
    }
    node_finder_.buildRangeTree();
    for (const auto& line : buffer) {
        auto line_split = splitStr(line, ":");
        auto src_node_str = splitStr(line_split[0], ",");
        auto src_node = Node(std::stod(src_node_str[0]), std::stod(src_node_str[1]));
        NodeID src_node_id = node_finder_.findNode(src_node).value();
        auto tgt_nodes_str = splitStr(line_split[1], ";");
        for (const auto& tgt_node_info : tgt_nodes_str) {
            auto tgt_node_str = splitStr(tgt_node_info, ",");
            if (tgt_node_str.size() != 2) {
                LOG(ERROR) << "Target node in " << line << " is invalid!!!";
                throw std::runtime_error("Target node in " + line + " is invalid!!!");
            }
            auto tgt_node = Node(std::stod(tgt_node_str[0]), std::stod(tgt_node_str[1]));
            auto tgt_node_id = node_finder_.findNode(tgt_node).value_or(-1);
            if (tgt_node_id == -1) {
                LOG(ERROR) << "Unable to find target node in " << line << "!!!";
                throw std::runtime_error("Unable to find target node in " + line + "!!!");
            }
            boost::add_edge(src_node_id, tgt_node_id, Edge(calEdgeCost(src_node, tgt_node)),
                cpl_graph_);
        }
    }
    LOG(INFO) << "Successfully loaded map from file: " << filename << ".";
}

bool Map::isNodeExist(NodeID node_id) const
{
    return node_id < boost::num_vertices(cpl_graph_) && node_id >= 0;
}

bool Map::isEdgeExist(NodeID src_node, NodeID tgt_node) const
{
    auto [_, is_exist] = boost::edge(src_node, tgt_node, cpl_graph_);
    return is_exist;
}

bool Map::removeNode(NodeID node_to_remove)
{
    if (!this->isNodeExist(node_to_remove)
        || filtered_nodes_.count(node_to_remove)) {
        return false;
    }
    filtered_nodes_.insert(node_to_remove);
    return true;
}

bool Map::removeEdge(NodeID src_node, NodeID tgt_node)
{
    auto [edge, is_exist] = boost::edge(src_node, tgt_node, cpl_graph_);
    if (!is_exist || filtered_edges_.count(edge)) {
        return false;
    }
    filtered_edges_.insert(edge);
    return true;
}

bool Map::isNodeRemoved(NodeID node_id) const
{
    return filtered_nodes_.count(node_id);
}

bool Map::isEdgeRemoved(NodeID src_node, NodeID tgt_node) const
{
    auto [edge, is_exist] = boost::edge(src_node, tgt_node, cpl_graph_);
    return (is_exist) ? filtered_edges_.count(edge) : false;
}

void Map::recoverNode(NodeID node_to_recover)
{
    if (this->isNodeExist(node_to_recover)) {
        filtered_nodes_.erase(node_to_recover);
    }
}

void Map::recoverEdge(NodeID src_node, NodeID tgt_node)
{
    auto [edge, is_exist] = boost::edge(src_node, tgt_node, cpl_graph_);
    if (is_exist) {
        filtered_edges_.erase(edge);
    }
}

std::vector<k_SPwLO::NodeID> Map::getOutNodes(NodeID src_node) const
{
    auto out_nodes = std::vector<NodeID>();
    if (this->isNodeExist(src_node)) {
        for (auto [edge_itr, _edge_itr] = boost::out_edges(src_node, filtered_graph_);
             edge_itr != _edge_itr; ++edge_itr) {
            out_nodes.emplace_back(boost::target(*edge_itr, filtered_graph_));
        }
    }
    return out_nodes;
}

std::vector<k_SPwLO::NodeID> Map::getInNodes(NodeID tgt_node) const
{
    auto in_nodes = std::vector<NodeID>();
    if (this->isNodeExist(tgt_node)) {
        for (auto [edge_itr, _edge_itr] = boost::in_edges(tgt_node, filtered_graph_);
             edge_itr != _edge_itr; ++edge_itr) {
            in_nodes.emplace_back(boost::source(*edge_itr, filtered_graph_));
        }
    }
    return in_nodes;
}

double Map::getEdgeCost(NodeID src_node, NodeID tgt_node) const
{
    auto [edge, is_exist] = boost::edge(src_node, tgt_node, cpl_graph_);
    return (is_exist) ? cpl_graph_[edge].cost_ : -1.0;
}

double Map::estHeuristicCost(NodeID src_node, NodeID tgt_node) const
{
    return (this->isNodeExist(src_node) && this->isNodeExist(tgt_node))
        ? std::abs(cpl_graph_[src_node].x_ - cpl_graph_[tgt_node].x_)
            + std::abs(cpl_graph_[src_node].y_ - cpl_graph_[tgt_node].y_)
        : -1.0;
}

std::string Map::getNodeInfo(NodeID node_id) const
{
    if (!this->isNodeExist(node_id)) {
        return "";
    }
    const auto& node_info = cpl_graph_[node_id];
    std::ostringstream msg_to_return;
    msg_to_return << node_id << std::setprecision(3) << ":{x:"
                  << node_info.x_ << ",y:" << node_info.y_ << "}";
    return msg_to_return.str();
}

void Map::addNode(double x, double y)
{
    auto _ = boost::add_vertex(Node(x, y), cpl_graph_);
}

void Map::addEdge(NodeID src_node, NodeID tgt_node, double cost)
{
    if (this->isNodeExist(src_node) && this->isNodeExist(tgt_node)) {
        boost::add_edge(src_node, tgt_node, Edge(cost), cpl_graph_);
    }
}