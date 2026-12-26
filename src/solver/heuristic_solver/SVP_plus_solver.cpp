#include "SVP_plus_solver.h"

#include <cmath>

#include "../../container/shortest_path_tree.h"
#include "../../util/node_with_cost.h"

namespace k_spwlo {
namespace {
// 若前驱与后继在同一条边上互指，移动拼接点不改变任何节点。
// 沿两个方向标记整条公共链，所有链合计只访问线性数量的节点。
void markEquivalent(NodeID via, const ShortestPathTree& forward, const ShortestPathTree& reverse,
                    std::vector<bool>& covered) {
    covered[via] = true;
    const auto follow = [&](const ShortestPathTree& tree, const ShortestPathTree& other) {
        auto node = via;
        while (true) {
            const auto next = tree.link(node);
            if (next < 0 || other.link(next) != node) {
                return;
            }
            covered[next] = true;
            node = next;
        }
    };
    follow(forward, reverse);
    follow(reverse, forward);
}

// 每条公共链选编号最小的有效经由点。首条路径所在链无需再次拼接。
auto buildQueue(const Query& query, const ShortestPathTree& forward,
                const ShortestPathTree& reverse, std::vector<double>& via_costs) {
    std::vector<bool> covered(via_costs.size(), false);
    markEquivalent(query.tgt_node, forward, reverse, covered);
    std::vector<NodeWithCost> candidates;
    candidates.reserve(via_costs.size());
    for (size_t index = 0; index < via_costs.size(); ++index) {
        const auto node = static_cast<NodeID>(index);
        if (node == query.src_node || node == query.tgt_node || !forward.hasFinitePath(node) ||
            !reverse.hasFinitePath(node)) {
            continue;
        }
        const double left = forward.getCostOfNode(node);
        const double total = left + reverse.getCostOfNode(node);
        if (std::isfinite(total)) {
            via_costs[index] = total;
        }
        if (covered[index]) {
            continue;
        }
        markEquivalent(node, forward, reverse, covered);
        candidates.emplace_back(node, reverse.lowerBound(node, left));
    }
    return buildMinDHeap<NodeWithCost>(2, std::move(candidates));
}
}

Solution SVPPlusSolver::findKShortestPaths(const Query& query) {
    begin(query);
    if (query.src_node == query.tgt_node) {
        return {Path({query.src_node}, map_)};
    }
    const ShortestPathTree forward(query.src_node, true, map_);
    ++stats_.trees;
    if (forward.getCostOfNode(query.tgt_node) < 0) {
        return {};
    }
    Solution result;
    result.reserve(std::min<size_t>(query.k, map_.getNumNodes()));
    result.emplace_back(forward.getPathOfNode(query.tgt_node));
    if (query.k == 1) {
        return result;
    }
    // 有限候选的所有前缀都必须在正向树中可达。
    std::vector<bool> domain(map_.getNumNodes());
    for (size_t node = 0; node < domain.size(); ++node) {
        domain[node] = forward.hasFinitePath(node);
    }
    const ShortestPathTree reverse(query.tgt_node, map_, domain);
    stats_.suffix_steps = reverse.suffixSteps();
    ++stats_.trees;
    stats_.via_costs.assign(map_.getNumNodes(), -1);
    auto queue = buildQueue(query, forward, reverse, stats_.via_costs);
    while (!queue.empty() && result.size() < static_cast<size_t>(query.k)) {
        const auto entry = queue.popAndReturn();
        const auto via = entry.node_id_;
        auto path = forward.getPathOfNode(via);
        // 沿后继直接扩展前半段，遇到已访问节点或溢出即放弃。
        for (auto node = reverse.link(via); node >= 0; node = reverse.link(node)) {
            if (path.containsNode(node)) {
                ++stats_.cycles;
                break;
            }
            if (!std::isfinite(path.getCost() + map_.getEdgeCost(path.back(), node))) {
                break;
            }
            path.emplaceBack(node, map_);
        }
        if (path.back() != query.tgt_node) {
            ++stats_.candidates;
            continue;
        }
        // 小数候选的真实键可能比下界大，先修正堆序再判断重叠。
        const NodeWithCost actual(via, path.getCost());
        if (entry.cost_ < actual.cost_ && !queue.empty() && actual > queue.top()) {
            queue.push(actual);
            continue;
        }
        ++stats_.candidates;
        if (!Accepts(path, result, query.theta)) {
            ++stats_.overlap;
            continue;
        }
        result.emplace_back(std::move(path));
    }
    return result;
}
}
