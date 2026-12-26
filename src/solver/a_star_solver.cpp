#include "a_star_solver.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "../container/priority_queue.hpp"

namespace k_spwlo {
namespace {
// 与完整反向树使用相同的整数安全界，保留原有并列出队次序。
bool safeIntegerWeight(double weight, double limit) {
    return weight <= limit && std::trunc(weight) == weight;
}

// 受限反向树跳过入边时，只核对通往目标的边权，不计算后缀。
bool supportsIntegerBound(const MapInterface& map, NodeID target, double limit) {
    std::vector<bool> visited(map.getNumNodes(), false);
    std::vector<NodeID> pending;
    pending.reserve(visited.size());
    pending.emplace_back(target);
    visited[target] = true;
    for (size_t index = 0; index < pending.size(); ++index) {
        const auto node = pending[index];
        for (const auto previous : map.getInNodes(node)) {
            if (!map.isNodeAvailable(previous)) {
                throw std::invalid_argument("邻接含无效节点");
            }
            // 即使同一起点已访问，也要检查它通往其他节点的边。
            const double weight = map.getEdgeCost(previous, node);
            if (!std::isfinite(weight) || weight <= 0) {
                throw std::invalid_argument("边权必须是有限正数");
            }
            if (!safeIntegerWeight(weight, limit)) {
                return false;
            }
            if (!visited[previous]) {
                visited[previous] = true;
                pending.emplace_back(previous);
            }
        }
    }
    return true;
}

// 找到已遍历边权的公共二进制单位，缩小单位不会破坏旧边的整除性。
// 按最大边权检查缩放后的累加上限，零表示无法证明重组加法精确。
double refineUnit(double unit, double weight, double largest, double limit) {
    while (largest <= limit * unit) {
        if (std::fmod(weight, unit) == 0) {
            return unit;
        }
        unit *= 0.5;
    }
    return 0;
}

// 无法安全重组时，把新边放在后缀之前，按原行进顺序求和。
// 只读已定型的后继和边权，避免重新搜索或为每个点保存路径。
double prependCost(NodeID node, double weight, ShortestPaths& tree,
                   const std::vector<double>& suffix_edges) {
    double cost = weight;
    for (; tree.parent[node] >= 0; node = tree.parent[node]) {
        ++tree.suffix_steps;
        cost += suffix_edges[node];
    }
    return cost;
}

// 只有有限松弛耗尽后才传播溢出标记，有限路径始终优先。
void propagateOverflow(const MapInterface& map, bool forward, std::deque<NodeID>& pending,
                       ShortestPaths& tree, const std::vector<bool>& domain) {
    while (!pending.empty()) {
        const auto node = pending.front();
        pending.pop_front();
        if (tree.parent[node] != ShortestPaths::OVERFLOW) {
            continue;
        }
        for (auto next : forward ? map.getOutNodes(node) : map.getInNodes(node)) {
            if (!map.isNodeAvailable(next)) {
                throw std::invalid_argument("邻接含无效节点");
            }
            if (!domain.empty() && !domain[next]) {
                continue;
            }
            if (tree.parent[next] == -1 && !std::isfinite(tree.distance[next])) {
                tree.parent[next] = ShortestPaths::OVERFLOW;
                pending.push_back(next);
            }
        }
    }
}
}

double ShortestPaths::costOf(NodeID node) const {
    if (node < 0 || static_cast<size_t>(node) >= distance.size()) {
        return -1;
    }
    if (parent[node] == OVERFLOW) {
        throw std::overflow_error("目标距离溢出");
    }
    return std::isfinite(distance[node]) ? distance[node] : -1;
}

std::deque<NodeID> ShortestPaths::trace(NodeID node, bool forward) const {
    std::deque<NodeID> nodes;
    if (costOf(node) < 0) {
        return nodes;
    }
    for (; node != -1; node = parent[node]) {
        if (forward) {
            nodes.push_front(node);
        } else {
            nodes.push_back(node);
        }
    }
    return nodes;
}

PointSearch::PointSearch(const MapInterface& map) : map_(map) {
    const auto count = map.getNumNodes();
    paths_.distance.assign(count, std::numeric_limits<double>::infinity());
    paths_.parent.assign(count, -1);
    touched_.reserve(count);
    queue_.reserve(count);
}

void PointSearch::reset() {
    reset_nodes_ += touched_.size();
    for (auto node : touched_) {
        paths_.distance[node] = std::numeric_limits<double>::infinity();
        paths_.parent[node] = -1;
    }
    touched_.clear();
    queue_.clear();
}

void PointSearch::enqueue(NodeID node, NodeID parent, double cost, double estimate) {
    if (!std::isfinite(paths_.distance[node])) {
        touched_.emplace_back(node);
    }
    paths_.distance[node] = cost;
    paths_.parent[node] = parent;
    const auto key = cost + estimate;
    queue_.emplace_back(std::isfinite(key) ? key : cost, node, cost);
    std::push_heap(queue_.begin(), queue_.end(), std::greater<>{});
}

std::deque<NodeID> PointSearch::findPath(NodeID source, NodeID target) {
    if (map_.getNumNodes() != paths_.distance.size() || !map_.isNodeAvailable(source) ||
        !map_.isNodeAvailable(target)) {
        throw std::invalid_argument("点对搜索端点或图规模无效");
    }
    reset();
    ++searches_;
    enqueue(source, -1, 0, 0);
    while (!queue_.empty()) {
        std::pop_heap(queue_.begin(), queue_.end(), std::greater<>{});
        const auto [key, node, cost] = queue_.back();
        queue_.pop_back();
        if (cost != paths_.distance[node]) {
            continue;
        }
        if (node == target) {
            return paths_.trace(node, true);
        }
        // 局部与全局点对均按自己的目标计算启发值。
        map_.getOutEdges(node, neighbors_);
        for (const auto& [next, weight] : neighbors_) {
            if (!map_.isNodeAvailable(next)) {
                throw std::invalid_argument("邻接含无效节点");
            }
            if (cost >= paths_.distance[next]) {
                continue;
            }
            if (!std::isfinite(weight) || weight <= 0) {
                throw std::invalid_argument("边权必须是有限正数");
            }
            const auto improved = cost + weight;
            if (improved < paths_.distance[next]) {
                enqueue(next, node, improved, map_.estHeuristicCost(next, target));
            }
        }
    }
    return {};
}

std::deque<NodeID> AStarSolver::FindPath(NodeID source, NodeID target, const MapInterface& map) {
    if (!map.isNodeAvailable(source) || !map.isNodeAvailable(target)) {
        return {};
    }
    return Search(map, source, true, target).trace(target, true);
}

std::deque<NodeID> AStarSolver::FindFinitePath(NodeID source, NodeID target,
                                               const MapInterface& map) {
    return PointSearch(map).findPath(source, target);
}

ShortestPaths AStarSolver::Search(const MapInterface& map, NodeID root, bool forward,
                                  std::optional<NodeID> target, const std::vector<bool>& domain) {
    if (!map.isNodeAvailable(root) || (target && !map.isNodeAvailable(*target))) {
        throw std::invalid_argument("最短路端点无效");
    }
    const auto count = map.getNumNodes();
    if (!domain.empty() && (domain.size() != count || !domain[root])) {
        throw std::invalid_argument("搜索范围必须覆盖根节点并使用原图编号");
    }
    // 两条简单路径拼接至多含两倍节点数条边。
    const double exact_edge_limit = 0x1p52 / count;
    double largest_weight = 0;
    double suffix_unit = 1;
    bool skipped_incoming = false;
    ShortestPaths tree{std::vector<double>(count, std::numeric_limits<double>::infinity()),
                       std::vector<NodeID>(count, -1)};
    std::vector<double> suffix_edges(forward ? 0 : count);
    std::deque<NodeID> pending;
    using Key = std::pair<double, NodeID>;
    auto queue = createEmptyMinPriQueue<NodeID, Key>();
    queue.reserve(count);
    tree.distance[root] = 0;
    queue.push(root, Key{0, root});
    while (!queue.empty()) {
        const auto node = queue.popAndReturn().first;
        if (target == node) {
            return tree;
        }
        // 反向搜索只反转遍历方向，仍按原边读取代价。
        for (const auto next : forward ? map.getOutNodes(node) : map.getInNodes(node)) {
            if (!map.isNodeAvailable(next)) {
                throw std::invalid_argument("邻接含无效节点");
            }
            if (!domain.empty() && !domain[next]) {
                skipped_incoming = !forward;
                continue;
            }
            const double weight =
                forward ? map.getEdgeCost(node, next) : map.getEdgeCost(next, node);
            if (!std::isfinite(weight) || weight <= 0) {
                throw std::invalid_argument("边权必须是有限正数");
            }
            if (!safeIntegerWeight(weight, exact_edge_limit)) {
                tree.exact_sums = false;
            }
            // 公共单位仅用于反向建树，不放宽任意外部前缀的下界条件。
            if (!forward && suffix_unit > 0) {
                largest_weight = std::max(largest_weight, weight);
                if (!tree.exact_sums) {
                    suffix_unit = refineUnit(suffix_unit, weight, largest_weight, exact_edge_limit);
                }
            }
            // 正权扩展不会降低当前距离，先排除回边和已知更短的分支。
            if (tree.distance[node] >= tree.distance[next] || weight >= tree.distance[next]) {
                continue;
            }
            const double cost = forward || suffix_unit > 0
                                    ? tree.distance[node] + weight
                                    : prependCost(node, weight, tree, suffix_edges);
            if (!std::isfinite(cost) && tree.parent[next] == -1) {
                tree.parent[next] = ShortestPaths::OVERFLOW;
                pending.push_back(next);
            }
            if (cost >= tree.distance[next]) {
                continue;
            }
            tree.distance[next] = cost;
            tree.parent[next] = node;
            if (!forward) {
                suffix_edges[next] = weight;
            }
            const double estimate = target && forward ? map.estHeuristicCost(next, *target) : 0;
            // 启发相加溢出时仍保留真实的有限代价。
            const double priority = cost + estimate;
            const Key key{std::isfinite(priority) ? priority : cost, next};
            if (!queue.contains(next)) {
                queue.push(next, key);
            } else if (key < queue.getPriority(next)) {
                queue.updatePriority(next, key);
            }
        }
    }
    propagateOverflow(map, forward, pending, tree, domain);
    // 域内已否决整数估价，或没有被截断的支路时，无需额外遍历。
    if (skipped_incoming && tree.exact_sums) {
        tree.exact_sums = supportsIntegerBound(map, root, exact_edge_limit);
    }
    return tree;
}
}
