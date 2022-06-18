#include "multi_pass_solver.h"

using k_SPwLO::MultiPassSolver;

std::vector<k_SPwLO::Path> MultiPassSolver::findKShortestPaths(NodeID src_id, NodeID dst_id, int k, double theta)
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
    this->paths_pruned_by_lemma1.clear();
    // Line#2: while |P_LO| < k and last round updated P_LO do.
    while (solution.size() < k) {
        bool update_solution_last_round = tryToAddAlternativePath(src_id, dst_id, theta, solution);
        if (update_solution_last_round == false) {
            break;
        }
    }
    return solution;
}

bool MultiPassSolver::tryToAddAlternativePath(NodeID src_id, NodeID dst_id, double theta, std::vector<Path>& solution)
{
    // Line#3: initialize min-priority queue Q with <s, empty>.
    this->queue = buildMinDHeap<Path>(2, std::vector<Path>({ Path(std::deque<NodeID> { src_id }, this->map) }));
    // Line#5: while Q not empty do.
    while (!this->queue.empty()) {
        Path current_path = this->queue.popAndReturn();
        // Line#8: update result set.
        if (current_path.back() == dst_id) {
            solution.emplace_back(current_path);
            return true;
        }
        // Line#11: foreach outgoing edge (n, n_c) in E do.
        for (auto [e_i, e_end] = boost::out_edges(current_path.back(), this->map.graph); e_i != e_end; ++e_i) {
            NodeID n_c = boost::target(*e_i, this->map.graph);
            // Line#12: expand path p_c.
            std::optional<Path> p_c = current_path.emplaceBackToGenerateNewPath(n_c, this->map);
            if (p_c.has_value() == false) {
                continue;
            }
            Path new_path = p_c.value();
            // 如果这条路径之前已经因为Lemma 1而被剪枝显然此时也不合法。
            if (this->paths_pruned_by_lemma1.count(new_path) == 1) {
                continue;
            }
            // Line#14: pruned by Lemma 1.
            if (checkLemma1(new_path, solution, theta) == false) {
                this->paths_pruned_by_lemma1.insert(new_path);
                continue;
            }
            // Line#16: pruned by Lemma 2.
            if (checkLemma2(new_path, solution) == false) {
                continue;
            }
            // Line#18: remove from Q all p_c < P_LO p_c'.
            auto new_queue = createEmptyMinDHeap<Path>();
            for (const auto& prev_path : this->queue.getAll()) {
                if (new_path.back() == prev_path.back() && new_path.lessThanPLO(prev_path, solution)) {
                    continue;
                }
                new_queue.push(prev_path);
            }
            queue = std::move(new_queue);
            // 将路径cost加上到终点的heuristic distance作为heuristic cost以加快搜索。
            if (this->use_heuristic_cost) {
                double heuristic_dist = this->map.getManhattanDistance(new_path.back(), dst_id);
                new_path.setHeuristicCost(new_path.cost_ + heuristic_dist);
            }
            // Line#19: Q.push(<n_c, p_c>).
            this->queue.push(new_path);
        }
    }
    return false;
}

bool MultiPassSolver::checkLemma1(const Path& new_path, const std::vector<Path>& solution, double theta) const
{
    for (const auto& previous_path : solution) {
        if (new_path.getSimilarity(previous_path) >= theta) {
            return false;
        }
    }
    return true;
}

bool MultiPassSolver::checkLemma2(const Path& new_path, const std::vector<Path>& solution) const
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