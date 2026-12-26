#pragma once

#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../util/constants.h"

namespace k_spwlo {
// D叉堆(D-ary heap)数据结构。
template <typename T>
class DAryHeap {
protected:
    // 节点在堆中的位置。
    using NodePos = size_t;
    // 用于比较两节点大小的函数。
    using CmpFunc = std::function<bool(const T&, const T&)>;
    // 每个父节点最多可以有多少个子节点（不得小于2）。
    size_t d_ = 2;
    // 用于比较两节点的函数。
    CmpFunc cmp_func_;
    // 存储于堆中的节点。
    std::vector<T> nodes_;

public:
    // 使用堆中的节点nodes来构造堆。
    template <typename TNodes>
    explicit DAryHeap(int d, CmpFunc&& cmp_func, TNodes&& nodes)
        : d_(d), cmp_func_(std::move(cmp_func)), nodes_(std::forward<TNodes>(nodes)) {
        this->buildHeap();
    }
    // 默认使用二叉最小堆。
    DAryHeap() : cmp_func_(std::greater<T>()) {}
    // 复制全部节点及其对应的比较策略。
    DAryHeap(const DAryHeap&) = default;
    // 移走存储和比较器，源堆重新赋值后再用于堆操作。
    DAryHeap(DAryHeap&&) = default;
    // 按值接收，副本构造失败时目标的堆序和元素均不变。
    DAryHeap& operator=(DAryHeap other) noexcept {
        std::swap(d_, other.d_);
        cmp_func_.swap(other.cmp_func_);
        nodes_.swap(other.nodes_);
        return *this;
    }
    // 返回堆中存储的节点的数量。
    size_t size() const noexcept { return nodes_.size(); }
    // 判断堆是否为空。
    bool empty() const noexcept { return nodes_.empty(); }
    // 返回堆中存储的所有元素。
    const auto& getAll() const noexcept { return nodes_; }
    // 将一个节点node插入堆中，时间复杂度：O(d*log_d(N))。
    template <typename TNode>
    void push(TNode&& node) {
        nodes_.emplace_back(std::forward<TNode>(node));
        auto destination = size() - 1;
        try {
            // 比较完成前不交换，比较器抛错只需撤销末尾插入。
            while (destination > 0) {
                const auto parent = getParentNodePos(destination);
                if (!cmp_func_(nodes_[parent], nodes_.back())) {
                    break;
                }
                destination = parent;
            }
        } catch (...) {
            nodes_.pop_back();
            throw;
        }
        try {
            for (auto pos = size() - 1; pos != destination; pos = getParentNodePos(pos)) {
                swapNodes(pos, getParentNodePos(pos));
            }
        } catch (...) {
            // 元素交换可能部分完成，清空以保持容器可重用。
            nodes_.clear();
            throw;
        }
    }
    // 返回堆顶的节点。
    const T& top() const {
        if (nodes_.empty()) {
            throw std::out_of_range("The D-ary heap is empty!!!");
        }
        return nodes_.front();
    }
    // 移除堆顶的节点。
    void pop() { static_cast<void>(popAndReturn()); }
    // 返回移出的堆顶。调整中抛错时清空已部分变更的堆。
    T popAndReturn() {
        if (empty()) {
            throw std::out_of_range("堆为空");
        }
        try {
            T result = std::move(nodes_.front());
            if (size() > 1) {
                nodes_.front() = std::move(nodes_.back());
            }
            nodes_.pop_back();
            if (!empty()) {
                heapifyDown(0);
            }
            return result;
        } catch (...) {
            nodes_.clear();
            throw;
        }
    }

protected:
    // 构建堆，时间复杂度O(n)。
    void buildHeap() {
        if (d_ < 2 || d_ > static_cast<size_t>(std::numeric_limits<int>::max())) {
            throw std::invalid_argument("D must be lareger or equal to 2!!!");
        }
        for (NodePos pos_to_fix = nodes_.size() / d_ + 1; pos_to_fix > 0; --pos_to_fix) {
            this->heapifyDown(pos_to_fix - 1);
        }
    }
    // 判断堆中第node_pos个节点是否为叶节点。
    bool isLeafNode(NodePos node_pos) const noexcept { return d_ * node_pos + 2 > nodes_.size(); }
    // 按父下标和子序号计算子下标。
    NodePos getChildNodePos(NodePos parent_node_pos, size_t child_ord) const noexcept {
        return d_ * parent_node_pos + child_ord + 1;
    }
    // 返回堆中第child_pos个节点所属的父节点的位置。
    NodePos getParentNodePos(NodePos child_pos) const noexcept { return (child_pos - 1) / d_; }
    // 交换第i个和第j个节点的位置。
    void swapNodes(NodePos pos_i, NodePos pos_j) { std::swap(nodes_[pos_i], nodes_[pos_j]); }
    // 从指定位置向下修复堆序。
    void heapifyDown(NodePos pos_to_fix) {
        NodePos comp_est = pos_to_fix, cur_pos = pos_to_fix;
        while (!this->isLeafNode(cur_pos)) {
            for (size_t child_order = 0; child_order < d_; ++child_order) {
                auto child_node_pos = this->getChildNodePos(cur_pos, child_order);
                if (child_node_pos >= nodes_.size()) {
                    break;
                }
                if (cmp_func_(nodes_.at(comp_est), nodes_.at(child_node_pos))) {
                    comp_est = child_node_pos;
                }
            }
            if (cur_pos == comp_est) {
                return;
            }
            this->swapNodes(cur_pos, comp_est);
            cur_pos = comp_est;
        }
    }
};

// 构建空的最小堆。
template <typename T>
auto createEmptyMinDHeap(int d = 2) {
    return DAryHeap<T>(d, std::greater<T>(), std::vector<T>());
}

// 构建空的最大堆。
template <typename T>
auto createEmptyMaxDHeap(int d = 2) {
    return DAryHeap<T>(d, std::less<T>(), std::vector<T>());
}

// 使用堆中的节点nodes来构造最小堆。
template <typename T, typename TNodes>
auto buildMinDHeap(int d, TNodes&& nodes) {
    return DAryHeap<T>(d, std::greater<T>(), std::forward<TNodes>(nodes));
}

// 使用堆中的节点nodes来构造最大堆。
template <typename T, typename TNodes>
auto buildMaxDHeap(int d, TNodes&& nodes) {
    return DAryHeap<T>(d, std::less<T>(), std::forward<TNodes>(nodes));
}
}
