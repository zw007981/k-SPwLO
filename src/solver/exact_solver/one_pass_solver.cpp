#include "one_pass_solver.h"

#include "../search_label.h"

namespace k_spwlo {
Solution OnePassSolver::findKShortestPaths(const Query& query) {
    auto solution = initial(query);
    if (solution.empty() || query.k == 1 || query.src_node == query.tgt_node) {
        return solution;
    }
    // 保留每条可行简单前缀，不做同末端支配。
    PrefixSearch search(map_, query, solution, stats_, false, std::nullopt, filter_unreachable_);
    while (solution.size() < static_cast<size_t>(query.k)) {
        if (!search.next()) {
            break;
        }
    }
    return solution;
}
}
