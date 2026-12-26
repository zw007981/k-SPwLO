#pragma once

#include "check_solution.hpp"
#include "weighted_graph_fixture.hpp"

namespace k_spwlo::test_graph {
// 只在当前递归栈查重，原始边表独立于被测地图。
inline std::vector<Route> enumerate(const GraphData& data, const Query& query) {
    std::vector<Route> routes;
    Route stack{{query.src_node}, {}};
    stack.weights.reserve(data.count);
    const auto visit = [&](const auto& self, double length) -> void {
        // 不可表示的前缀不能产生有限备选路径。
        if (!std::isfinite(length)) {
            return;
        }
        if (stack.nodes.back() == query.tgt_node) {
            stack.length = length;
            routes.emplace_back(stack);
            return;
        }
        for (auto [from, to, weight] : data.edges) {
            if (from != stack.nodes.back() || data.removed_nodes.count(to) ||
                data.removed_edges.count({from, to}) ||
                std::find(stack.nodes.begin(), stack.nodes.end(), to) != stack.nodes.end()) {
                continue;
            }
            stack.nodes.emplace_back(to);
            stack.weights.emplace_back(weight);
            self(self, length + weight);
            stack.weights.pop_back();
            stack.nodes.pop_back();
        }
    };
    if (!data.removed_nodes.count(query.src_node)) {
        visit(visit, 0);
    }
    std::sort(routes.begin(), routes.end(),
              [](const Route& left, const Route& right) { return left.length < right.length; });
    return routes;
}
// 只用夹具边表传播可达性，独立于生产地图与有限路径枚举。
inline bool disconnected(const GraphData& data, const Query& query) {
    if (query.src_node < 0 || query.src_node >= data.count || query.tgt_node < 0 ||
        query.tgt_node >= data.count || data.removed_nodes.count(query.src_node) ||
        data.removed_nodes.count(query.tgt_node)) {
        return false;
    }
    std::vector<bool> reached(data.count, false);
    reached[query.src_node] = true;
    bool changed = true;
    while (changed && !reached[query.tgt_node]) {
        changed = false;
        for (const auto& [from, to, weight] : data.edges) {
            if (reached[from] && !reached[to] && !data.removed_nodes.count(to) &&
                !data.removed_edges.count({from, to})) {
                reached[to] = true;
                changed = true;
            }
        }
    }
    return !reached[query.tgt_node];
}
// 每轮以实际选中的并列分支为准，不足时额外验证耗尽。
inline bool exact(const GraphData& data, const Query& query, const Solution& solution) {
    if (solution.empty()) {
        return disconnected(data, query);
    }
    const auto all = enumerate(data, query);
    Solution chosen;
    chosen.reserve(solution.size());
    const auto available = [&](const Route& route) { return eligible(route, chosen, query.theta); };
    for (const auto& path : solution) {
        const auto first = std::find_if(all.begin(), all.end(), available);
        if (first == all.end() || first->length != path.cost_ ||
            std::none_of(first, all.end(), [&](const Route& route) {
                return route.nodes == path.nodes_ && route.length == path.cost_ && available(route);
            })) {
            return false;
        }
        chosen.emplace_back(path);
    }
    return chosen.size() == static_cast<size_t>(query.k) ||
           (chosen.size() < static_cast<size_t>(query.k) &&
            std::none_of(all.begin(), all.end(), available));
}
}
