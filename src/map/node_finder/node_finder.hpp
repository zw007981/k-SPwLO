#pragma once

#include <range_tree.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace custom_finder {
// 用于2维平面中点的快速查找。
template <typename TNode, typename TID = int>
class NodeFinder {
    using NodeID = TID;
    using RngTree = RangeTree::RangeTree<double, NodeID>;
    using RngTreePt = RangeTree::Point<double, NodeID>;
    using RngTreePts = std::vector<RngTreePt>;

public:
    // 使用允许的误差epsilon构造NodeFinder。
    explicit NodeFinder(double epsilon) : epsilon_(epsilon) {}
    // 使用默认值构造NodeFinder。
    explicit NodeFinder() = default;
    // 记录编号为id的node节点（注意如id重复会抛出异常）。
    void addNode(NodeID id, const TNode& node) {
        if (ids_.find(id) != ids_.end()) {
            throw std::invalid_argument("Node " + std::to_string(id) + " already exists!");
        } else {
            ids_.insert(id);
        }
        auto rng_tree_pt = RngTreePt({node.x(), node.y()}, id);
        rng_tree_pts_.push_back(std::move(rng_tree_pt));
        is_rng_tree_build_ = false;
    }
    // 添加完所有节点后构建range tree。
    void buildRangeTree() {
        if (rng_tree_pts_.empty()) {
            is_rng_tree_build_ = false;
        } else {
            rng_tree_ = std::make_unique<RngTree>(rng_tree_pts_);
            is_rng_tree_build_ = true;
        }
    }
    // 根据节点信息搜索节点id。
    std::optional<NodeID> findNode(const TNode& node) const {
        std::optional<NodeID> node_id = std::nullopt;
        if (is_rng_tree_build_) {
            auto candidates = rng_tree_->pointsInRange({node.x() - epsilon_, node.y() - epsilon_},
                                                       {node.x() + epsilon_, node.y() + epsilon_},
                                                       {true, true}, {true, true});
            auto size = candidates.size();
            node_id = (size > 1)    ? std::make_optional(FindNearestPoint(candidates, node).value())
                      : (size == 1) ? std::make_optional(candidates[0].value())
                                    : std::nullopt;
        }
        return node_id;
    }
    // 返回存储的节点的数量。
    size_t size() const { return rng_tree_pts_.size(); }
    // 返回range tree是否已经被成功构建。
    bool isRangeTreeBuild() const { return is_rng_tree_build_; }

protected:
    // 返回candidates中离node最近的节点（以Manhattan distance为准）。
    static const RngTreePt& FindNearestPoint(const RngTreePts& candidates, const TNode& node) {
        const auto distance = [&](const RngTreePt& point) {
            return std::abs(point.asVector()[0] - node.x()) +
                   std::abs(point.asVector()[1] - node.y());
        };
        return *std::min_element(
            candidates.begin(), candidates.end(),
            [&](const auto& left, const auto& right) { return distance(left) < distance(right); });
    }

protected:
    // x方向和y方向上允许的误差。
    double epsilon_{0.001};
    // Range tree是否已经构造完成。
    bool is_rng_tree_build_{false};
    // 存储的节点的id。
    std::set<NodeID> ids_;
    // 存储的节点。
    RngTreePts rng_tree_pts_;
    // 构建的range tree。
    std::unique_ptr<RngTree> rng_tree_;
};
}
