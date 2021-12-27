#include "path.h"

using k_SPwLO::Path;

Path::Path(const std::deque<NodeID>& _nodes, const Map& map)
{
    for (size_t i = 0; i < _nodes.size(); i++) {
        nodes.emplace_back(_nodes.at(i));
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
}

void Path::emplaceBack(NodeID node_id, const Map& map)
{
    if (this->size() == 0) {
        this->nodes.emplace_back(node_id);
        this->edge_to_weight.clear();
        this->cost = 0.0;
    } else {
        auto [ed, is_exist] = boost::edge(this->nodes.back(), node_id, map.graph);
        if (!is_exist) {
            LOG(logging::error) << "Edge " << map.getInfoOfNode(this->nodes.back()) << "-->"
                                << map.getInfoOfNode(node_id) << " doesn't exist!!!";
            throw std::invalid_argument("Edge doesn't exist!!!");
        } else {
            Edge edge = std::make_pair(this->nodes.back(), node_id);
            if (this->edge_to_weight.count(edge) == 1) {
                LOG(logging::error) << "Path must be loopless, but there is a duplicate edge" << map.getInfoOfNode(edge.first)
                                    << "-->" << map.getInfoOfNode(edge.second) << "!!!";
                throw std::invalid_argument("Duplicate edge found!!!");
            } else {
                double weight_of_edge = boost::get(boost::edge_weight_t(), map.graph, ed);
                this->nodes.emplace_back(node_id);
                this->edge_to_weight[edge] = weight_of_edge;
                this->cost += weight_of_edge;
            }
        }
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
    info_of_path << ".";
    return info_of_path.str();
}

Path Path::emplaceBackToGenerateNewPath(NodeID node_id, const Map& map) const
{
    Path new_path(*this);
    new_path.emplaceBack(node_id, map);
    return new_path;
}