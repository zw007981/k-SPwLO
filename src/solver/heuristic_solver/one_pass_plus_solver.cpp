#include "one_pass_plus_solver.h"

#include "../search_label.h"

namespace k_spwlo {
Solution OnePassPlusSolver::findKShortestPaths(const Query& query) {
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
    // 已被支配的标签不复活，只刷新仍有效的标签。
    PrefixSearch search(map_, query, solution, stats_, true, tree);
    while (solution.size() < static_cast<size_t>(query.k)) {
        if (!search.next()) {
            break;
        }
    }
    return solution;
}
}
