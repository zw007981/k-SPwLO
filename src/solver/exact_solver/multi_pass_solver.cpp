#include "multi_pass_solver.h"

#include "../search_label.h"

namespace k_spwlo {
Solution MultiPassSolver::findKShortestPaths(const Query& query) {
    auto solution = initial(query);
    if (solution.empty() || query.k == 1 || query.src_node == query.tgt_node) {
        return solution;
    }
    std::optional<ShortestPathTree> tree;
    if (use_bound_) {
        // 汇入目标但源点不可达的支路不可能成为后缀。
        tree.emplace(query.tgt_node, map_, reachableNodes(map_, query.src_node, true));
        stats_.suffix_steps = tree->suffixSteps();
        ++stats_.trees;
    }
    // 每轮按最新结果重新判断支配，复用静态图距离。
    while (solution.size() < static_cast<size_t>(query.k)) {
        PrefixSearch search(map_, query, solution, stats_, true, tree);
        if (!search.next()) {
            break;
        }
    }
    return solution;
}
}
