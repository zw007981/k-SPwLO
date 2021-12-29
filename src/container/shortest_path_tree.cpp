#include "shortest_path_tree.h"

using k_SPwLO::ShortestPathTree;

void ShortestPathTree::buildShortestPathTree()
{
    if (root < 0 || root >= boost::num_vertices(map.graph)) {
        LOG(logging::error) << "Root " << root << " must be valid!!!";
        throw std::invalid_argument("Root must be valid!!!");
    }
    for (auto [v_i, v_end] = boost::vertices(map.graph); v_i != v_end; ++v_i) {
        if (from_src) {
            n_to_path[*v_i] = DijkstraSolver::findPath(root, *v_i, map);
        } else {
            n_to_path[*v_i] = DijkstraSolver::findPath(*v_i, root, map);
        }
    }
}

double ShortestPathTree::getCostOfNode(NodeID node_id) const
{
    if (n_to_path.count(node_id) == 1 && n_to_path.at(node_id).empty() == false) {
        return n_to_path.at(node_id).getCost();
    }
    return -1;
}

k_SPwLO::Path ShortestPathTree::getPathOfNode(NodeID node_id) const
{
    if (n_to_path.count(node_id) == 1) {
        return n_to_path.at(node_id);
    }
    return Path();
}