#include "search_label.h"

#include <cmath>

namespace k_spwlo {
std::vector<bool> reachableNodes(const MapInterface& map, NodeID root, bool forward) {
    if (!map.isNodeAvailable(root)) {
        throw std::invalid_argument("连通性搜索根节点无效");
    }
    std::vector<bool> reached(map.getNumNodes(), false);
    std::vector<NodeID> pending;
    pending.reserve(reached.size());
    pending.emplace_back(root);
    reached[root] = true;
    for (size_t index = 0; index < pending.size(); ++index) {
        const auto node = pending[index];
        for (auto next : forward ? map.getOutNodes(node) : map.getInNodes(node)) {
            if (!map.isNodeAvailable(next)) {
                throw std::invalid_argument("邻接含无效节点");
            }
            if (!reached[next]) {
                reached[next] = true;
                pending.emplace_back(next);
            }
        }
    }
    return reached;
}

bool SearchLabel::dominates(const SearchLabel& other) const {
    if (!valid || !other.valid || node != other.node || cost >= other.cost ||
        shared.size() != other.shared.size()) {
        return false;
    }
    return std::equal(shared.begin(), shared.end(), other.shared.begin(), std::less_equal<>());
}

PrefixSearch::PrefixSearch(const MapInterface& map, const Query& query, Solution& accepted,
                           SearchStats& stats, bool dominance,
                           std::optional<std::reference_wrapper<const ShortestPathTree>> bound,
                           bool filter_unreachable)
    : map_(map),
      query_(query),
      accepted_(accepted),
      stats_(stats),
      bound_(bound),
      reachable_(filter_unreachable ? reachableNodes(map, query.tgt_node, false)
                                    : std::vector<bool>{}),
      first_label_(map.getNumNodes(), std::numeric_limits<size_t>::max()),
      buckets_(dominance ? map.getNumNodes() : 0) {
    if (!map.isNodeAvailable(query.src_node) || !map.isNodeAvailable(query.tgt_node)) {
        throw std::invalid_argument("前缀搜索端点无效");
    }
    ++stats_.rounds;
    labels_.reserve(map.getNumNodes());
    push({query.src_node, 0, 0, std::vector<double>(accepted.size(), 0)});
}

bool PrefixSearch::contains(size_t index, NodeID node) const {
    // 父下标严格递减，早于首次出现编号的祖先都可以跳过。
    while (index >= first_label_[node]) {
        ++stats_.parent_visits;
        if (labels_[index].node == node) {
            return true;
        }
        if (index == 0) {
            break;
        }
        index = labels_[index].parent;
    }
    return false;
}

Path PrefixSearch::recover(size_t index) const {
    std::deque<NodeID> nodes;
    while (index != 0) {
        nodes.push_front(labels_[index].node);
        index = labels_[index].parent;
    }
    nodes.push_front(query_.src_node);
    return Path(nodes, map_);
}

bool PrefixSearch::retain(const SearchLabel& label) {
    auto& bucket = buckets_[label.node];
    // 首尾等长意味着整桶等长。严格支配不成立，保留所有并列前缀。
    if (bucket.empty() ||
        (labels_[bucket.front()].cost == label.cost && labels_[bucket.back()].cost == label.cost)) {
        bucket.emplace_back(labels_.size());
        return true;
    }
    const auto shorter_end =
        std::lower_bound(bucket.begin(), bucket.end(), label.cost,
                         [&](size_t index, double cost) { return labels_[index].cost < cost; });
    if (std::any_of(bucket.begin(), shorter_end, [&](size_t index) {
            ++stats_.dominance_checks;
            return labels_[index].dominates(label);
        })) {
        ++stats_.dominated;
        return false;
    }
    // 只淘汰严格更长的前缀，刷新时稳定删除仍保持桶序。
    const auto longer =
        std::upper_bound(shorter_end, bucket.end(), label.cost,
                         [&](double cost, size_t index) { return cost < labels_[index].cost; });
    const auto position = longer - bucket.begin();
    const auto discard = [&](size_t index) {
        auto& old = labels_[index];
        ++stats_.dominance_checks;
        if (label.dominates(old)) {
            old.valid = false;
            ++stats_.dominated;
        }
        return !old.valid;
    };
    bucket.erase(std::remove_if(longer, bucket.end(), discard), bucket.end());
    bucket.insert(bucket.begin() + position, labels_.size());
    return true;
}

void PrefixSearch::push(SearchLabel label) {
    const double estimate = bound_ ? bound_->get().lowerBound(label.node, label.cost) : label.cost;
    if (estimate < 0 || (!buckets_.empty() && !retain(label))) {
        return;
    }
    if (!std::isfinite(estimate)) {
        throw std::overflow_error("前缀估价溢出");
    }
    queue_.emplace(estimate, labels_.size());
    first_label_[label.node] = std::min(first_label_[label.node], labels_.size());
    labels_.emplace_back(std::move(label));
    ++stats_.pushed;
    stats_.peak = std::max(stats_.peak, queue_.size());
}

void PrefixSearch::extend(size_t parent, NodeID next) {
    if (!map_.isNodeAvailable(next)) {
        throw std::invalid_argument("出邻接含无效节点");
    }
    if (!reachable_.empty() && !reachable_[next]) {
        ++stats_.unreachable;
        return;
    }
    if (contains(parent, next)) {
        ++stats_.cycles;
        return;
    }
    const auto from = labels_[parent].node;
    const auto weight = map_.getEdgeCost(from, next);
    auto shared = labels_[parent].shared;
    for (size_t index = 0; index < accepted_.size(); ++index) {
        const auto& path = accepted_[index];
        if (path.containsEdge({from, next})) {
            shared[index] += weight;
        }
        if (!BaseSolver::WithinLimit(shared[index], path.getCost(), query_.theta)) {
            ++stats_.overlap;
            return;
        }
    }
    // 正权后缀不可能使溢出的前缀重新变得可表示。
    const double cost = labels_[parent].cost + weight;
    if (std::isfinite(cost)) {
        push({next, parent, cost, std::move(shared)});
    }
}

bool PrefixSearch::next() {
    if (queue_.empty()) {
        return false;
    }
    // 统一在再次取解前刷新，外部无需维护向量维度。
    if (labels_.front().shared.size() != accepted_.size()) {
        refresh();
    }
    while (!queue_.empty()) {
        const size_t index = queue_.top().second;
        queue_.pop();
        ++stats_.popped;
        if (!labels_[index].valid) {
            ++stats_.stale;
            continue;
        }
        const auto node = labels_[index].node;
        if (node == query_.tgt_node) {
            ++stats_.candidates;
            auto path = recover(index);
            labels_[index].valid = false;
            if (BaseSolver::Accepts(path, accepted_, query_.theta)) {
                accepted_.emplace_back(std::move(path));
                return true;
            }
            continue;
        }
        // 扩容可能移动父标签，因此只保留下标和值。
        for (auto next : map_.getOutNodes(node)) {
            extend(index, next);
        }
    }
    return false;
}

void PrefixSearch::refresh() {
    if (labels_.empty()) {
        return;
    }
    // 父下标必小于子下标，一次正向扫描等价于逐条回溯。
    // 即使父标签已被支配，也必须为有效后代计算新维度。
    for (size_t version = labels_.front().shared.size(); version < accepted_.size(); ++version) {
        const auto& path = accepted_[version];
        std::vector<double> shared(labels_.size(), 0);
        labels_.front().shared.emplace_back(0);
        for (size_t index = 1; index < labels_.size(); ++index) {
            auto& label = labels_[index];
            const auto from = labels_[label.parent].node;
            shared[index] = shared[label.parent];
            if (path.containsEdge({from, label.node})) {
                shared[index] += map_.getEdgeCost(from, label.node);
            }
            if (!label.valid) {
                continue;
            }
            label.shared.emplace_back(shared[index]);
            if (!BaseSolver::WithinLimit(shared[index], path.getCost(), query_.theta)) {
                label.valid = false;
                ++stats_.overlap;
                stats_.invalidated_goals += label.node == query_.tgt_node;
            }
        }
    }
    for (auto& bucket : buckets_) {
        bucket.erase(std::remove_if(bucket.begin(), bucket.end(),
                                    [&](size_t index) { return !labels_[index].valid; }),
                     bucket.end());
    }
}
}
