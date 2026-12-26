#pragma once

#include <boost/multiprecision/cpp_bin_float.hpp>
#include <cmath>
#include <limits>
#include <set>

#include "../src/solver/base_solver.h"

namespace k_spwlo::test_graph {
// 参考路径只依赖节点顺序和原始边表。
struct Route {
    // 候选行进方向的节点。
    std::deque<NodeID> nodes;
    // 每一步的独立边权。
    std::vector<double> weights;
    // 路径总长。
    double length = 0;
};
// 从候选顺序逐边匹配已选序列，独立于生产索引。
inline bool eligible(const Route& route, const Solution& chosen, double theta) {
    for (const auto& path : chosen) {
        if (route.nodes == path.nodes_) {
            return false;
        }
        double shared = 0;
        for (size_t step = 0; step < route.weights.size(); ++step) {
            const auto& nodes = route.nodes;
            if (std::search(path.nodes_.begin(), path.nodes_.end(), nodes.begin() + step,
                            nodes.begin() + step + 2) != path.nodes_.end()) {
                shared += route.weights[step];
            }
        }
        // 113 位有效精度足够保留两个 53 位有效数的精确乘积。
        using Wide = boost::multiprecision::cpp_bin_float_quad;
        if (path.cost_ <= 0 || Wide(shared) >= Wide(theta) * Wide(path.cost_)) {
            return false;
        }
    }
    return true;
}
// 空解只按可通行邻接判断，边权求和溢出不影响连通性。
inline bool reachable(const MapInterface& map, NodeID source, NodeID target) {
    std::vector<bool> seen(map.getNumNodes(), false);
    std::vector<NodeID> pending;
    pending.reserve(seen.size());
    seen.at(source) = true;
    pending.emplace_back(source);
    for (size_t index = 0; index < pending.size(); ++index) {
        if (pending[index] == target) {
            return true;
        }
        for (auto next : map.getOutNodes(pending[index])) {
            if (!seen.at(next)) {
                seen[next] = true;
                pending.emplace_back(next);
            }
        }
    }
    return false;
}
// 用朴素 Bellman-Ford 校验非空解的首条距离。
inline double distance(const MapInterface& map, NodeID source, NodeID target) {
    std::vector<double> best(map.getNumNodes(), std::numeric_limits<double>::infinity());
    best.at(source) = 0;
    for (size_t pass = 1; pass < best.size(); ++pass) {
        bool changed = false;
        for (size_t node = 0; node < best.size(); ++node) {
            if (!std::isfinite(best[node])) {
                continue;
            }
            for (auto next : map.getOutNodes(node)) {
                const auto length = best[node] + map.getEdgeCost(node, next);
                if (length < best[next]) {
                    best[next] = length;
                    changed = true;
                }
            }
        }
        if (!changed) {
            break;
        }
    }
    return best[target];
}
}

namespace k_spwlo {
// 公共契约不要求近似算法穷尽所有路径。
class CheckSolution {
public:
    // 从地图重新核对查询结果的边、代价、顺序和阈值。
    static bool IsSolutionValid(const Query& query, const Solution& solution,
                                const MapInterface& map) {
        if (query.k < 1 || solution.size() > static_cast<size_t>(query.k) ||
            !(query.theta > 0 && query.theta <= 1) || !map.isNodeExist(query.src_node) ||
            !map.isNodeExist(query.tgt_node) || map.isNodeRemoved(query.src_node) ||
            map.isNodeRemoved(query.tgt_node)) {
            return false;
        }
        if (solution.empty()) {
            return !test_graph::reachable(map, query.src_node, query.tgt_node);
        }
        const double shortest = test_graph::distance(map, query.src_node, query.tgt_node);
        if (solution.front().cost_ != shortest) {
            return false;
        }
        Solution chosen;
        chosen.reserve(solution.size());
        for (const auto& path : solution) {
            if (!std::isfinite(path.cost_) || path.empty() ||
                path.nodes_.front() != query.src_node || path.back() != query.tgt_node ||
                path.edge_to_wgt_.size() != path.size() - 1 ||
                std::set<NodeID>(path.nodes_.begin(), path.nodes_.end()).size() != path.size() ||
                (!chosen.empty() && chosen.back().cost_ > path.cost_)) {
                return false;
            }
            test_graph::Route route{path.nodes_, {}};
            route.weights.reserve(path.size() - 1);
            for (size_t step = 1; step < path.size(); ++step) {
                const auto from = path.nodes_[step - 1];
                const auto to = path.nodes_[step];
                if (!map.isEdgeExist(from, to) || map.isEdgeRemoved(from, to) ||
                    map.isNodeRemoved(from) || map.isNodeRemoved(to)) {
                    return false;
                }
                const double weight = map.getEdgeCost(from, to);
                auto cached = path.edge_to_wgt_.find({from, to});
                if (cached == path.edge_to_wgt_.end() || cached->second != weight) {
                    return false;
                }
                route.weights.emplace_back(weight);
                route.length += weight;
            }
            if (route.length != path.cost_ || !test_graph::eligible(route, chosen, query.theta)) {
                return false;
            }
            chosen.emplace_back(path);
        }
        return true;
    }
};
}
