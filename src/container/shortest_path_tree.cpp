#include "shortest_path_tree.h"

#include <cmath>

namespace k_spwlo {
ShortestPathTree::ShortestPathTree(NodeID root, bool forward, const MapInterface& map)
    : map_(map), forward_(forward), tree_(AStarSolver::Search(map, root, forward)) {}

ShortestPathTree::ShortestPathTree(NodeID target, const MapInterface& map,
                                   const std::vector<bool>& domain)
    : map_(map),
      forward_(false),
      tree_(AStarSolver::Search(map, target, false, std::nullopt, domain)) {}

double ShortestPathTree::getCostOfNode(NodeID node) const { return tree_.costOf(node); }

bool ShortestPathTree::hasFinitePath(NodeID node) const {
    return node >= 0 && static_cast<size_t>(node) < tree_.distance.size() &&
           std::isfinite(tree_.distance[node]);
}

NodeID ShortestPathTree::link(NodeID node) const {
    return hasFinitePath(node) ? tree_.parent[node] : -1;
}

double ShortestPathTree::lowerBound(NodeID node, double prefix) const {
    if (node < 0 || static_cast<size_t>(node) >= tree_.distance.size()) {
        return -1;
    }
    // 反向树只保留一种后缀，换一条后缀后逐边累加仍可能有限。
    if (tree_.parent[node] == ShortestPaths::OVERFLOW) {
        return prefix;
    }
    if (!std::isfinite(tree_.distance[node])) {
        return -1;
    }
    // 树内整数后缀至多为 2^52，前缀同样受限才保证每步整数和精确。
    constexpr double MAX_INTEGER_PREFIX = 0x1p52;
    if (tree_.exact_sums && prefix >= 0 && prefix <= MAX_INTEGER_PREFIX &&
        std::trunc(prefix) == prefix) {
        return prefix + tree_.distance[node];
    }
    return prefix;
}

Path ShortestPathTree::getPathOfNode(NodeID node) const {
    return Path(tree_.trace(node, forward_), map_);
}
}
