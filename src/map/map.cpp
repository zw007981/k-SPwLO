#include "map.h"

#include <cmath>
#include <deque>
#include <fstream>

using k_spwlo::Map;

namespace {
// 坐标两侧允许空白，拒绝数值前缀后的其他内容。
double parseCoordinate(const std::string& field) {
    size_t consumed = 0;
    const double value = std::stod(field, &consumed);
    if (!std::isfinite(value) || field.find_first_not_of(" \t", consumed) != std::string::npos) {
        throw std::invalid_argument("非法地图坐标 " + field);
    }
    return value;
}

// 起点和终点使用相同语法，避免查找时截断非法坐标。
k_spwlo::Node parseNode(const std::string& field) {
    const auto comma = field.find(',');
    if (comma == std::string::npos) {
        throw std::invalid_argument("地图节点缺少坐标分隔符");
    }
    return k_spwlo::Node(parseCoordinate(field.substr(0, comma)),
                         parseCoordinate(field.substr(comma + 1)));
}
}

void Map::loadMapFromFile(const std::string& filename) {
    if (getNumNodes() > 0) {
        LOG(WARNING) << "地图已加载，忽略重复读取 " << filename;
        return;
    }
    std::ifstream input(filename);
    if (!input) {
        throw std::runtime_error("无法打开地图 " + filename);
    }
    // 先按数据行分配连续编号，待所有节点就绪再解析出边。
    std::deque<std::string> adjacency;
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line.front() == '#') {
            continue;
        }
        const auto colon = line.find(':');
        if (colon == std::string::npos || line.find(':', colon + 1) != std::string::npos) {
            throw std::invalid_argument("地图行缺少或重复分隔符");
        }
        const auto node = parseNode(line.substr(0, colon));
        addNode(node.x(), node.y());
        node_finder_.addNode(static_cast<NodeID>(adjacency.size()), node);
        adjacency.emplace_back(line.substr(colon + 1));
    }
    if (adjacency.empty() || input.bad()) {
        throw std::runtime_error("无法读取地图数据 " + filename);
    }
    node_finder_.buildRangeTree();
    for (size_t index = 0; index < adjacency.size(); ++index) {
        const auto& targets = adjacency[index];
        if (targets.empty()) {
            continue;
        }
        const auto source_id = static_cast<NodeID>(index);
        const auto& source = cpl_graph_[source_id];
        size_t start = 0;
        while (true) {
            const auto end = targets.find(';', start);
            const auto point = parseNode(targets.substr(start, end - start));
            const auto target_id = node_finder_.findNode(point);
            if (!target_id) {
                throw std::invalid_argument("目标节点不在地图中");
            }
            // 实际边权取两端坐标距离，独立于启发开关。
            const auto& target = cpl_graph_[*target_id];
            addEdge(source_id, *target_id,
                    std::abs(source.x() - target.x()) + std::abs(source.y() - target.y()));
            if (end == std::string::npos) {
                break;
            }
            start = end + 1;
        }
    }
    LOG(INFO) << "Loaded map from " << filename;
}

bool Map::isNodeExist(NodeID node_id) const {
    return node_id >= 0 && static_cast<size_t>(node_id) < getNumNodes();
}

bool Map::isEdgeExist(NodeID src_node, NodeID tgt_node) const {
    if (!isNodeExist(src_node) || !isNodeExist(tgt_node)) {
        return false;
    }
    return edge_index_.count({src_node, tgt_node}) != 0;
}

bool Map::removeNode(NodeID node_to_remove) {
    if (!this->isNodeExist(node_to_remove) || filtered_nodes_.count(node_to_remove)) {
        return false;
    }
    filtered_nodes_.insert(node_to_remove);
    return true;
}

bool Map::removeEdge(NodeID src_node, NodeID tgt_node) {
    if (!isNodeExist(src_node) || !isNodeExist(tgt_node)) {
        return false;
    }
    const auto edge = edge_index_.find({src_node, tgt_node});
    return edge != edge_index_.end() && filtered_edges_.insert(edge->second).second;
}

bool Map::isNodeRemoved(NodeID node_id) const { return filtered_nodes_.count(node_id); }

bool Map::isEdgeRemoved(NodeID src_node, NodeID tgt_node) const {
    if (!isNodeExist(src_node) || !isNodeExist(tgt_node)) {
        return false;
    }
    const auto edge = edge_index_.find({src_node, tgt_node});
    return edge != edge_index_.end() && filtered_edges_.count(edge->second);
}

void Map::recoverNode(NodeID node_to_recover) {
    if (this->isNodeExist(node_to_recover)) {
        filtered_nodes_.erase(node_to_recover);
    }
}

void Map::recoverEdge(NodeID src_node, NodeID tgt_node) {
    if (!isNodeExist(src_node) || !isNodeExist(tgt_node)) {
        return;
    }
    const auto edge = edge_index_.find({src_node, tgt_node});
    if (edge != edge_index_.end()) {
        filtered_edges_.erase(edge->second);
    }
}

std::vector<k_spwlo::NodeID> Map::getOutNodes(NodeID src_node) const {
    auto out_nodes = std::vector<NodeID>();
    if (isNodeAvailable(src_node)) {
        out_nodes.reserve(boost::out_degree(src_node, cpl_graph_));
        for (auto [edge_it, edge_end] = boost::out_edges(src_node, filtered_graph_);
             edge_it != edge_end; ++edge_it) {
            out_nodes.emplace_back(boost::target(*edge_it, filtered_graph_));
        }
    }
    return out_nodes;
}

std::vector<k_spwlo::NodeID> Map::getInNodes(NodeID tgt_node) const {
    auto in_nodes = std::vector<NodeID>();
    if (isNodeAvailable(tgt_node)) {
        in_nodes.reserve(boost::in_degree(tgt_node, cpl_graph_));
        for (auto [edge_it, edge_end] = boost::in_edges(tgt_node, filtered_graph_);
             edge_it != edge_end; ++edge_it) {
            in_nodes.emplace_back(boost::source(*edge_it, filtered_graph_));
        }
    }
    return in_nodes;
}

double Map::getEdgeCost(NodeID src_node, NodeID tgt_node) const {
    if (!isNodeExist(src_node) || !isNodeExist(tgt_node)) {
        return -1;
    }
    const auto edge = edge_index_.find({src_node, tgt_node});
    return edge != edge_index_.end() ? cpl_graph_[edge->second].cost_ : -1.0;
}

double Map::estHeuristicCost(NodeID src_node, NodeID tgt_node) const {
    if (!metric_) {
        return 0;
    }
    return (this->isNodeExist(src_node) && this->isNodeExist(tgt_node))
               ? std::abs(cpl_graph_[src_node].x_ - cpl_graph_[tgt_node].x_) +
                     std::abs(cpl_graph_[src_node].y_ - cpl_graph_[tgt_node].y_)
               : -1.0;
}

k_spwlo::Node Map::getNodePosition(NodeID node_id) const {
    if (!isNodeExist(node_id)) {
        throw std::out_of_range("地图节点编号越界");
    }
    return cpl_graph_[node_id];
}

std::string Map::getNodeInfo(NodeID node_id) const {
    if (!this->isNodeExist(node_id)) {
        return "";
    }
    const auto& node_info = cpl_graph_[node_id];
    std::ostringstream msg_to_return;
    msg_to_return << node_id << std::setprecision(3) << ":{x:" << node_info.x_
                  << ",y:" << node_info.y_ << "}";
    return msg_to_return.str();
}

void Map::addNode(double x, double y) {
    if (!std::isfinite(x) || !std::isfinite(y)) {
        throw std::invalid_argument("地图坐标必须有限");
    }
    // 坐标差和两轴求和都须能用双精度精确表示。
    metric_ = metric_ && std::trunc(x) == x && std::trunc(y) == y && std::abs(x) <= 0x1p50 &&
              std::abs(y) <= 0x1p50;
    boost::add_vertex(Node(x, y), cpl_graph_);
}

void Map::addEdge(NodeID src_node, NodeID tgt_node, double cost) {
    if (!isNodeExist(src_node) || !isNodeExist(tgt_node) || !std::isfinite(cost) || cost <= 0) {
        throw std::invalid_argument("无效端点、重复边或非法边权");
    }
    const auto [position, inserted] = edge_index_.try_emplace({src_node, tgt_node});
    if (!inserted) {
        throw std::invalid_argument("同方向平行边");
    }
    try {
        position->second = boost::add_edge(src_node, tgt_node, Edge(cost), cpl_graph_).first;
    } catch (...) {
        edge_index_.erase(position);
        throw;
    }
    // 预留至多 31 位节点编号和一位估价求和空间。
    metric_ = metric_ && std::trunc(cost) == cost && cost <= 0x1p21 &&
              cost >= estHeuristicCost(src_node, tgt_node);
}
