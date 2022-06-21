#include "path.h"

using k_SPwLO::Path;

Path::Path(const std::deque<NodeID>& _nodes, const MapInterface& map)
{
    for (size_t i = 0; i < _nodes.size(); i++) {
        nodes_.emplace_back(_nodes.at(i));
        if (i < _nodes.size() - 1) {
            if (!map.isEdgeExist(_nodes.at(i), _nodes.at(i + 1))) {
                LOG(ERROR) << "Edge " << map.getNodeInfo(_nodes.at(i)) << "-->"
                           << map.getNodeInfo(_nodes.at(i + 1)) << " doesn't exist!!!";
                throw std::invalid_argument("Edge doesn't exist!!!");
            } else {
                auto edge = std::make_pair(_nodes.at(i), _nodes.at(i + 1));
                if (edge_to_wgt_.count(edge) == 1) {
                    LOG(ERROR) << "Path must be loopless, but there is a duplicate edge" << map.getNodeInfo(edge.first)
                               << "-->" << map.getNodeInfo(edge.second) << "!!!";
                    throw std::invalid_argument("Duplicate edge found!!!");
                } else {
                    double wgt_of_edge = map.getEdgeCost(_nodes.at(i), _nodes.at(i + 1));
                    edge_to_wgt_[edge] = wgt_of_edge;
                    cost_ += wgt_of_edge;
                }
            }
        }
    }
    heuristic_cost_ = cost_;
}

k_SPwLO::NodeID Path::back() const
{
    return (this->empty()) ? -1 : nodes_.back();
}

std::string Path::getInfoOfPath(const MapInterface& map) const
{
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

bool Path::containsNode(NodeID node) const
{
    return std::find(nodes_.begin(), nodes_.end(), node) != nodes_.end();
}

bool Path::containsEdge(const EdgeID& edge) const
{
    return edge_to_wgt_.find(edge) != edge_to_wgt_.end();
}

void Path::emplaceBack(NodeID node_id, const MapInterface& map)
{
    if (this->size() == 0) {
        nodes_.emplace_back(node_id);
        edge_to_wgt_.clear();
        cost_ = 0.0;
        heuristic_cost_ = 0.0;
    } else if (this->containsNode(node_id) == true) {
        LOG(ERROR) << "Path is supposed to be loopless, but try to add a node " << map.getNodeInfo(node_id)
                   << " to path( " << this->getInfoOfPath(map) << ")!!!";
        throw std::invalid_argument("Path is supposed to be loopless!!!");
    } else {
        if (!map.isEdgeExist(nodes_.back(), node_id)) {
            LOG(ERROR) << "Edge " << map.getNodeInfo(nodes_.back()) << "-->"
                       << map.getNodeInfo(node_id) << " doesn't exist!!!";
            throw std::invalid_argument("Edge doesn't exist!!!");
        } else {
            double wgt_of_edge = map.getEdgeCost(nodes_.back(), node_id);
            edge_to_wgt_[std::make_pair(nodes_.back(), node_id)] = wgt_of_edge;
            cost_ += wgt_of_edge;
            heuristic_cost_ = cost_;
            nodes_.emplace_back(node_id);
        }
    }
}

std::optional<Path> Path::emplaceBackToGenerateNewPath(NodeID node_id, const MapInterface& map) const
{
    Path new_path(*this);
    try {
        new_path.emplaceBack(node_id, map);
    } catch (const std::exception& e) {
        return std::optional<Path>();
    }
    return std::make_optional(new_path);
}

void Path::append(const Path& another, const MapInterface& map)
{
    if (another.empty()) {
        return;
    }
    if (!this->empty()) {
        if (*this->nodes_.rbegin() != *another.nodes_.begin()) {
            LOG(ERROR) << "The last node of first path " << map.getNodeInfo(*this->nodes_.rbegin())
                       << " must be as same as the first node of second path "
                       << map.getNodeInfo(*another.nodes_.begin()) << "!!!";
            throw std::invalid_argument("Nodes must be the same!!!");
        }
        for (size_t i = 0; i < another.nodes_.size() - 1; i++) {
            this->emplaceBack(another.nodes_.at(i + 1), map);
        }
    } else {
        *this = Path(another);
    }
}

void Path::setHeuristicCost(double _heuristic_cost)
{
    if (_heuristic_cost > cost_) {
        heuristic_cost_ = _heuristic_cost;
    }
}

double Path::getSimilarity(const Path& another) const
{
    if (another.getCost() < 0.001) {
        LOG(WARNING) << "The cost of a path must be positive, but now it's "
                     << another.getCost() << "!";
        return -1.0;
    } else {
        double overlap = 0.0;
        for (const auto& [edge, weight] : edge_to_wgt_) {
            if (another.containsEdge(edge)) {
                overlap += weight;
            }
        }
        return overlap / another.getCost();
    }
}

bool Path::lessThanPLO(const Path& another, const std::vector<Path>& solution) const
{
    // l_this < l_another and for any p in solution, Sim(this,p) <= Sim(another,p).
    if (cost_ < another.getCost()) {
        for (const auto& p : solution) {
            if (getSimilarity(p) > another.getSimilarity(p)) {
                return false;
            }
        }
        return true;
    }
    return false;
}