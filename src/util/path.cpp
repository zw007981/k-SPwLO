#include "path.h"

namespace k_spwlo {
Path::Path(const std::deque<NodeID>& nodes, const MapInterface& map) {
    edge_to_wgt_.reserve(nodes.size());
    visited_.reserve(nodes.size());
    for (auto node : nodes) {
        emplaceBack(node, map);
    }
}

k_spwlo::NodeID Path::back() const { return (this->empty()) ? -1 : nodes_.back(); }

std::string Path::getInfoOfPath(const MapInterface& map) const {
    std::ostringstream info_of_path;
    info_of_path << "Path info: cost = " << cost_ << ", details = ";
    bool is_first_element = true;
    for (auto node : nodes_) {
        if (is_first_element) {
            info_of_path << map.getNodeInfo(node);
            is_first_element = false;
        } else {
            info_of_path << "-->" << map.getNodeInfo(node);
        }
    }
    return info_of_path.str();
}

bool Path::containsNode(NodeID node) const { return visited_.count(node) != 0; }

bool Path::containsEdge(const EdgeID& edge) const {
    return edge_to_wgt_.find(edge) != edge_to_wgt_.end();
}

void Path::emplaceBack(NodeID node_id, const MapInterface& map) {
    if (!map.isNodeAvailable(node_id) || containsNode(node_id)) {
        throw std::invalid_argument("路径节点无效或重复");
    }
    if (!empty()) {
        const auto from = back();
        if (!map.isEdgeAvailable(from, node_id)) {
            throw std::invalid_argument("路径边不可通行");
        }
        const double weight = map.getEdgeCost(from, node_id);
        if (!std::isfinite(cost_ + weight)) {
            throw std::overflow_error("路径代价溢出");
        }
        edge_to_wgt_.emplace(EdgeID{from, node_id}, weight);
        cost_ += weight;
    }
    nodes_.emplace_back(node_id);
    visited_.emplace(node_id);
    heuristic_cost_ = cost_;
}

std::optional<Path> Path::emplaceBackToGenerateNewPath(NodeID node_id,
                                                       const MapInterface& map) const {
    if (!map.isNodeAvailable(node_id) || containsNode(node_id) ||
        (!empty() && !map.isEdgeAvailable(back(), node_id))) {
        return std::nullopt;
    }
    Path result(*this);
    result.emplaceBack(node_id, map);
    return result;
}

void Path::append(const Path& another, const MapInterface& map) {
    if (another.empty()) {
        return;
    }
    if (!empty() && back() != another.nodes_.front()) {
        throw std::invalid_argument("拼接端点不一致");
    }
    // 先校验完整序列，避免末尾出现环时破坏原路径。
    auto combined = nodes_;
    combined.insert(combined.end(), another.nodes_.begin() + (empty() ? 0 : 1),
                    another.nodes_.end());
    *this = Path(combined, map);
}

void Path::setHeuristicCost(double estimate) {
    if (!std::isfinite(estimate) || estimate < cost_) {
        throw std::invalid_argument("估计代价无效");
    }
    heuristic_cost_ = estimate;
}

double Path::sharedWeight(const Path& accepted) const {
    double shared = 0;
    for (size_t index = 1; index < size(); ++index) {
        const EdgeID edge{nodes_[index - 1], nodes_[index]};
        if (accepted.containsEdge(edge)) {
            shared += edge_to_wgt_.at(edge);
        }
    }
    return shared;
}

double Path::getSimilarity(const Path& another) const {
    return another.cost_ > 0 ? sharedWeight(another) / another.cost_ : -1;
}

bool Path::lessThanPLO(const Path& another, const std::vector<Path>& solution) const {
    return cost_ < another.cost_ &&
           std::all_of(solution.begin(), solution.end(), [&](const Path& path) {
               return sharedWeight(path) <= another.sharedWeight(path);
           });
}
}
