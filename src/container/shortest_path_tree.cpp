#include "shortest_path_tree.h"

using k_SPwLO::ShortestPathTree;

void ShortestPathTree::buildShortestPathTree()
{
    if (!map.isNodeExist(root)) {
        LOG(ERROR) << "Root " << root << " must be valid!!!";
        throw std::invalid_argument("Root must be valid!!!");
    }
    for (NodeID node = 0; node < map.getNumNodes(); node++) {
        if (from_src) {
            n_to_path[node] = Path { AStarSolver::findPath(root, node, map), map };
        } else {
            n_to_path[node] = Path { AStarSolver::findPath(node, root, map), map };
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