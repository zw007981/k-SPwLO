#include "one_pass_plus_solver.h"

using k_SPwLO::OnePassPlusSolver;

std::vector<k_SPwLO::Path> OnePassPlusSolver::findKShortestPaths(NodeID src_id, NodeID dst_id, int k, double theta)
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
    // Line#1: P_LO <- {shortest path p_0(s->t)}.
    solution.emplace_back(shortest_path);
    // Line#2: initialize min-priority queue Q with <s, empty>.
    this->queue = buildMinDHeap<Path>(2, std::vector<Path>({ Path(std::deque<NodeID> { src_id }, this->map) }));
    // Line#4: while P_LO contains less than k paths and Q not empty.
    while (solution.size() < k && !this->queue.empty()) {
        tryToAddAlternativePath(src_id, dst_id, theta, solution);
    }
    return solution;
}

void OnePassPlusSolver::tryToAddAlternativePath(NodeID src_id, NodeID dst_id, double theta, std::vector<Path>& solution)
{
    // Line#5: <n, p_n> <- Q.pop().
    Path current_path = this->queue.popAndReturn();
    // Line#6: if n = t then.
    if (current_path.back() == dst_id) {
        // Line#7: update result set.
        solution.emplace_back(current_path);
        // Line#8: foreach label <n', l(p_n')> in Q do.
        auto new_queue = createEmptyMinDHeap<Path>();
        for (const auto& sub_path : this->queue.getAll()) {
            // Line#9: if Sim(p_n', p_i) > theta for any p_i in P_LO then.
            bool is_similarity_valid = false;
            for (const auto& path : solution) {
                if (sub_path.getSimilarity(path) < theta) {
                    is_similarity_valid = true;
                }
            }
            // Line#10: Remove <n', l(p_n')> from Q.
            if (!is_similarity_valid) {
                this->paths_pruned_by_lemma1.insert(sub_path);
            } else {
                new_queue.push(sub_path);
            }
        }
        this->queue = std::move(new_queue);
    } else {
        // Line#12: foreach outgoing edge (n, n_c) in E do.
        for (auto [e_i, e_end] = boost::out_edges(current_path.back(), this->map.graph); e_i != e_end; ++e_i) {
            NodeID n_c = boost::target(*e_i, this->map.graph);
            // Line#13: expand path p_c.
            std::optional<Path> p_c = current_path.emplaceBackToGenerateNewPath(n_c, this->map);
            if (p_c.has_value() == false) {
                continue;
            }
            Path new_path = p_c.value();
            // 如果这条路径之前已经因为Lemma 1而被剪枝显然此时也不合法。
            if (this->paths_pruned_by_lemma1.count(new_path) == 1) {
                continue;
            } else if (checkLemma1(new_path, solution, theta) == false) {
                // Line#15: pruned by Lemma 1.
                this->paths_pruned_by_lemma1.insert(new_path);
                continue;
            } else if (checkLemma2(new_path, solution) == false) {
                // Line#17: pruned by Lemma 2.
                continue;
            } else {
                // Line#19: remove from Q all p_c < P_LO p_c'.
                auto new_queue = createEmptyMinDHeap<Path>();
                for (const auto& prev_path : this->queue.getAll()) {
                    if (new_path.back() == prev_path.back() && new_path.lessThanPLO(prev_path, solution)) {
                        continue;
                    } else {
                        new_queue.push(prev_path);
                    }
                }
                this->queue = std::move(new_queue);
                // 将路径cost加上到终点的heuristic distance作为heuristic cost以加快搜索。
                if (this->use_heuristic_cost) {
                    double heuristic_dist = this->map.getManhattanDistance(new_path.back(), dst_id);
                    new_path.setHeuristicCost(new_path.cost_ + heuristic_dist);
                }
                // Line#20: Q.push(<n_c, p_c>).
                this->queue.push(new_path);
            }
        }
    }
}

bool OnePassPlusSolver::checkLemma1(const Path& new_path, const std::vector<Path>& solution, double theta) const
{
    for (const auto& previous_path : solution) {
        if (new_path.getSimilarity(previous_path) >= theta) {
            return false;
        }
    }
    return true;
}

bool OnePassPlusSolver::checkLemma2(const Path& new_path, const std::vector<Path>& solution) const
{
    for (const auto& p_c : this->queue.getAll()) {
        if (new_path.back() == p_c.back()) {
            if (p_c.lessThanPLO(new_path, solution) == true) {
                return false;
            }
        }
    }
    return true;
}