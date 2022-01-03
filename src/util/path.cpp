#include "path.h"

using k_SPwLO::Path;

Path::Path(const std::deque<NodeID>& _nodes, const Map& map)
{
    for (size_t i = 0; i < _nodes.size(); i++) {
        nodes.emplace_back(_nodes.at(i));
        boost::hash_combine(seed, _nodes.at(i));
        if (i < _nodes.size() - 1) {
            auto [ed, is_exist] = boost::edge(_nodes.at(i), _nodes.at(i + 1), map.graph);
            if (!is_exist) {
                LOG(logging::error) << "Edge " << map.getInfoOfNode(_nodes.at(i)) << "-->"
                                    << map.getInfoOfNode(_nodes.at(i + 1)) << " doesn't exist!!!";
                throw std::invalid_argument("Edge doesn't exist!!!");
            } else {
                Edge edge = std::make_pair(_nodes.at(i), _nodes.at(i + 1));
                if (this->edge_to_weight.count(edge) == 1) {
                    LOG(logging::error) << "Path must be loopless, but there is a duplicate edge" << map.getInfoOfNode(edge.first)
                                        << "-->" << map.getInfoOfNode(edge.second) << "!!!";
                    throw std::invalid_argument("Duplicate edge found!!!");
                } else {
                    double weight_of_edge = boost::get(boost::edge_weight_t(), map.graph, ed);
                    edge_to_weight[edge] = weight_of_edge;
                    this->cost += weight_of_edge;
                }
            }
        }
    }
    this->heuristic_cost = this->cost;
}

k_SPwLO::NodeID Path::end() const
{
    if (this->empty()) {
        return -1;
    } else {
        return *this->nodes.rbegin();
    }
}

std::string Path::getInfoOfPath(const Map& map) const
{
    std::ostringstream info_of_path;
    info_of_path << "Path info: cost = " << this->cost << ", details = ";
    bool is_first_element = true;
    for (auto node : this->nodes) {
        if (is_first_element) {
            info_of_path << map.getInfoOfNode(node);
            is_first_element = false;
        } else {
            info_of_path << "-->" << map.getInfoOfNode(node);
        }
    }
    return info_of_path.str();
}

bool Path::containsNode(NodeID node) const
{
    auto it = std::find(this->nodes.begin(), this->nodes.end(), node);
    return it != this->nodes.end();
}

void Path::emplaceBack(NodeID node_id, const Map& map)
{
    boost::hash_combine(this->seed, node_id);
    if (this->size() == 0) {
        this->nodes.emplace_back(node_id);
        this->edge_to_weight.clear();
        this->cost = 0.0;
        this->heuristic_cost = 0.0;
    } else if (this->containsNode(node_id) == true) {
        LOG(logging::trace) << "Path is supposed to be loopless, but try to add a node " << map.getInfoOfNode(node_id)
                            << " to path( " << this->getInfoOfPath(map) << ")!!!";
        throw std::invalid_argument("Path is supposed to be loopless!!!");
    } else {
        auto [ed, is_exist] = boost::edge(this->nodes.back(), node_id, map.graph);
        if (!is_exist) {
            LOG(logging::error) << "Edge " << map.getInfoOfNode(this->nodes.back()) << "-->"
                                << map.getInfoOfNode(node_id) << " doesn't exist!!!";
            throw std::invalid_argument("Edge doesn't exist!!!");
        }
        double weight_of_edge = boost::get(boost::edge_weight_t(), map.graph, ed);
        this->nodes.emplace_back(node_id);
        this->edge_to_weight[std::make_pair(this->nodes.back(), node_id)] = weight_of_edge;
        this->cost += weight_of_edge;
        this->heuristic_cost = this->cost;
    }
}

std::optional<Path> Path::emplaceBackToGenerateNewPath(NodeID node_id, const Map& map) const
{
    Path new_path(*this);
    try {
        new_path.emplaceBack(node_id, map);
    } catch (const std::exception& e) {
        return std::optional<Path>();
    }
    return std::make_optional(new_path);
}

void Path::append(const Path& another, const Map& map)
{
    if (another.empty()) {
        return;
    }
    if (!this->empty()) {
        if (*this->nodes.rbegin() != *another.nodes.begin()) {
            LOG(logging::error) << "The last node of first path " << map.getInfoOfNode(*this->nodes.rbegin())
                                << " must be as same as the first node of second path "
                                << map.getInfoOfNode(*another.nodes.begin()) << "!!!";
            throw std::invalid_argument("Nodes must be the same!!!");
        }
        for (size_t i = 0; i < another.nodes.size() - 1; i++) {
            this->emplaceBack(another.nodes.at(i + 1), map);
        }
    } else {
        *this = Path(another);
    }
}

void Path::setHeuristicCost(double _heuristic_cost)
{
    if (_heuristic_cost > this->cost) {
        this->heuristic_cost = _heuristic_cost;
    }
}