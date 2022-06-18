#include "SVP_plus_solver.h"

using k_SPwLO::SVPPlusSolver;

std::vector<k_SPwLO::Path> SVPPlusSolver::findKShortestPaths(NodeID src_id, NodeID dst_id, int k, double theta)
{
    checkInput(src_id, dst_id, k, theta, this->map);
    printInputInfo(src_id, dst_id, k, theta, this->map);
    std::vector<Path> solution;
    Path shortest_path = DijkstraSolver::findPath(src_id, dst_id, this->map);
    if (shortest_path.empty()) {
        LOG(logging::warning) << "Can not find path from " << this->map.getInfoOfNode(src_id)
                              << " to " << this->map.getInfoOfNode(dst_id) << "!";
        return solution;
    } else if (k == 1) {
        solution.emplace_back(shortest_path);
        return solution;
    }
    solution.emplace_back(shortest_path);
    this->queue = createEmptyMinDHeap<NodeWithCost>();
    // 从路径规划起点开始扩展的ShortestPathTree。
    auto tree_from_src = std::make_shared<ShortestPathTree>(src_id, true, this->map);
    // 向路径规划终点扩展的ShortestPathTree。
    auto tree_to_dst = std::make_shared<ShortestPathTree>(dst_id, false, this->map);
    // Line#5: Q.push(<n, d(s,n)+d(n,t)>).
    this->updateQueue(*tree_from_src, *tree_to_dst);
    // Line#7: while P_LO contains less than k paths and Q not empty do.
    while (solution.size() < k && !this->queue.empty()) {
        NodeID n = this->queue.popAndReturn().node_id_;
        // Line#9: p_n <-- RetriveSingleViaPath(T_sn, T_nt, n).
        Path path_n = tree_from_src->getPathOfNode(n);
        path_n.append(tree_to_dst->getPathOfNode(n), this->map);
        // Line#10: if Sim(p_n, p) <= theta for all p in P_LO then.
        bool similarity_valid = true;
        for (const auto& prev_path : solution) {
            if (path_n.getSimilarity(prev_path) >= theta) {
                similarity_valid = false;
                break;
            }
        }
        // Line#11: update result set.
        if (similarity_valid == true) {
            solution.emplace_back(path_n);
        }
    }
    return solution;
}

void SVPPlusSolver::updateQueue(const ShortestPathTree& tree_from_src, const ShortestPathTree& tree_to_dst)
{
    for (auto [v_i, v_end] = boost::vertices(map.graph); v_i != v_end; ++v_i) {
        double d_sn { tree_from_src.getCostOfNode(*v_i) }, d_nt { tree_to_dst.getCostOfNode(*v_i) };
        if (d_sn > 0.0 && d_nt > 0.0) {
            queue.push(NodeWithCost(*v_i, d_sn + d_nt));
        }
    }
}