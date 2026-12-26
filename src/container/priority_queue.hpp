#pragma once

#include <functional>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../util/constants.h"

namespace k_spwlo {
enum class PriQueueTyp {
    // 最小键优先。
    MIN_PRI_QUEUE,
    // 最大键优先。
    MAX_PRI_QUEUE
};

// 基于多叉堆的优先队列，维护元素到下标的索引。
template <typename T, typename TPri, typename THash = std::hash<T>>
class PriQueue {
protected:
    // 节点，包含有元素的基本信息和优先级。
    using Node = std::pair<T, TPri>;
    // 节点在堆中的位置。
    using NodePos = size_t;
    // 用于比较两节点大小的函数。
    using CmpFunc = std::function<bool(const TPri&, const TPri&)>;
    // 每个父节点最多可以有多少个子节点（不得小于2）。
    size_t d_ = 2;
    // 优先队列的种类。
    PriQueueTyp typ_;
    // 用于比较两节点的函数。
    CmpFunc cmp_func_;
    // 存储于堆中的节点。
    std::vector<Node> nodes_;
    // 从元素到它们在堆中位置的映射。
    std::unordered_map<T, NodePos, THash> element_to_pos_;

public:
    // 由元素序列和对应优先级构造队列。
    explicit PriQueue(int d, PriQueueTyp typ, CmpFunc&& cmp_func, const std::vector<T>& elements,
                      const std::vector<TPri>& priorities)
        : d_(d),
          typ_(typ),
          cmp_func_(std::move(cmp_func)),
          nodes_(AssembleHeap(elements, priorities)),
          element_to_pos_(BuildElementToPos(elements)) {
        this->buildHeap();
    }
    // 默认按最小键弹出。
    PriQueue() : typ_(PriQueueTyp::MIN_PRI_QUEUE), cmp_func_(std::greater<>()) {}
    // 同步复制比较策略、节点和反查表。
    PriQueue(const PriQueue&) = default;
    // 移走存储和比较器，源队列重新赋值后再用于队列操作。
    PriQueue(PriQueue&&) = default;
    // 先完成参数的复制或移动，再一次提交所有关联状态。
    PriQueue& operator=(PriQueue other) noexcept {
        static_assert(noexcept(element_to_pos_.swap(other.element_to_pos_)),
                      "队列赋值需要可无异常交换的哈希策略");
        element_to_pos_.swap(other.element_to_pos_);
        nodes_.swap(other.nodes_);
        cmp_func_.swap(other.cmp_func_);
        std::swap(d_, other.d_);
        std::swap(typ_, other.typ_);
        return *this;
    }
    // 预分配元素和反查索引。
    void reserve(size_t count) {
        nodes_.reserve(count);
        element_to_pos_.reserve(count);
    }
    // 返回队列中存储的节点的数量。
    size_t size() const noexcept { return nodes_.size(); }
    // 判断队列是否为空。
    bool empty() const noexcept { return nodes_.empty(); }
    // 判断一个元素element是否在队列中。
    bool contains(const T& element) const {
        return element_to_pos_.find(element) != element_to_pos_.end();
    }
    // 元素与优先级构造成功后才发布索引，重复元素抛错。
    template <typename TElement, typename TPriority>
    void push(TElement&& element, TPriority&& priority) {
        nodes_.emplace_back(std::forward<TElement>(element), std::forward<TPriority>(priority));
        NodePos destination;
        try {
            destination = riseDestination(size() - 1, nodes_.back().second);
            if (!element_to_pos_.emplace(nodes_.back().first, size() - 1).second) {
                throw std::logic_error("元素已存在");
            }
        } catch (...) {
            nodes_.pop_back();
            throw;
        }
        rise(size() - 1, destination);
    }
    // 沿优先级改善方向更新键，比较失败时保留旧键。
    void updatePriority(const T& element, TPri priority) {
        const auto position = element_to_pos_.at(element);
        auto& previous = nodes_[position].second;
        if (!cmp_func_(previous, priority)) {
            throw std::logic_error(typ_ == PriQueueTyp::MIN_PRI_QUEUE ? "最小堆只能降键"
                                                                      : "最大堆只能升键");
        }
        const auto destination = riseDestination(position, priority);
        try {
            previous = std::move(priority);
        } catch (...) {
            clear();
            throw;
        }
        rise(position, destination);
    }
    // 查询已有元素的键，缺失时抛出越界异常。
    const TPri& getPriority(const T& element) const {
        return nodes_.at(element_to_pos_.at(element)).second;
    }
    // 返回队列中的第一个元素。
    const T& top() const {
        if (nodes_.empty()) {
            throw std::out_of_range("The priority queue is empty!!!");
        }
        return nodes_.front().first;
    }
    // 返回队列中的第一个元素和它的优先级。
    const Node& topNode() const {
        if (nodes_.empty()) {
            throw std::out_of_range("The priority queue is empty!!!");
        }
        return nodes_.front();
    }
    // 移除队列中的第一个元素。
    void pop() { static_cast<void>(popAndReturn()); }
    // 移出并返回堆顶，移动尾元素而不复制键值。
    Node popAndReturn() {
        if (empty()) {
            throw std::out_of_range("优先队列为空");
        }
        const auto first = element_to_pos_.find(nodes_.front().first);
        try {
            Node result = std::move(nodes_.front());
            element_to_pos_.erase(first);
            if (size() > 1) {
                nodes_.front() = std::move(nodes_.back());
                element_to_pos_.at(nodes_.front().first) = 0;
            }
            nodes_.pop_back();
            if (!empty()) {
                heapifyDown(0);
            }
            return result;
        } catch (...) {
            clear();
            throw;
        }
    }
    // 若移动或交换中途抛错，放弃部分更新的数据并同时清理索引。
    void clear() noexcept {
        nodes_.clear();
        element_to_pos_.clear();
    }

protected:
    // 在写入新键前确定上浮终点，避免比较器异常破坏堆序。
    NodePos riseDestination(NodePos pos, const TPri& priority) const {
        while (pos > 0) {
            const auto parent = getParentNodePos(pos);
            if (!cmp_func_(nodes_[parent].second, priority)) {
                break;
            }
            pos = parent;
        }
        return pos;
    }
    // 按已确定的祖先路径交换，并同步反查位置。
    void rise(NodePos pos, NodePos destination) {
        try {
            while (pos != destination) {
                const auto parent = getParentNodePos(pos);
                swapNodes(pos, parent);
                pos = parent;
            }
        } catch (...) {
            clear();
            throw;
        }
    }
    // 构建从输入的元素到它在堆中位置的映射。
    static auto BuildElementToPos(const std::vector<T>& elements) {
        decltype(element_to_pos_) element_to_pos;
        element_to_pos.reserve(elements.size());
        NodePos node_pos = 0;
        for (const auto& element : elements) {
            if (!element_to_pos.emplace(element, node_pos).second) {
                throw std::invalid_argument("重复建堆元素");
            }
            node_pos++;
        }
        return element_to_pos;
    }
    // 根据输入的元素和优先级生成未经排序的堆。
    static auto AssembleHeap(const std::vector<T>& elements, const std::vector<TPri>& priorities) {
        if (elements.size() != priorities.size()) {
            throw std::invalid_argument(
                "Number of elements must be equal to number of priorities!!!");
        }
        decltype(nodes_) nodes;
        nodes.reserve(elements.size());
        for (size_t i = 0; i < elements.size(); i++) {
            nodes.emplace_back(elements.at(i), priorities.at(i));
        }
        return nodes;
    }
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
    // 比较位置为i和j的两个节点的优先级的大小。
    bool cmpNodes(NodePos pos_i, NodePos pos_j) const {
        return cmp_func_(nodes_.at(pos_i).second, nodes_.at(pos_j).second);
    }
    // 交换第i个和第j个节点的位置。
    void swapNodes(NodePos pos_i, NodePos pos_j) {
        std::swap(element_to_pos_.at(nodes_[pos_i].first), element_to_pos_.at(nodes_[pos_j].first));
        std::swap(nodes_[pos_i], nodes_[pos_j]);
    }
    // 从指定位置向下修复堆序。
    void heapifyDown(NodePos pos_to_fix) {
        NodePos pos_to_cmp = pos_to_fix, cur_pos = pos_to_fix;
        while (!this->isLeafNode(cur_pos)) {
            for (size_t child_order = 0; child_order < d_; ++child_order) {
                NodePos child_node_pos = this->getChildNodePos(cur_pos, child_order);
                if (child_node_pos >= nodes_.size()) {
                    break;
                }
                if (this->cmpNodes(pos_to_cmp, child_node_pos)) {
                    pos_to_cmp = child_node_pos;
                }
            }
            if (cur_pos == pos_to_cmp) {
                return;
            }
            this->swapNodes(cur_pos, pos_to_cmp);
            cur_pos = pos_to_cmp;
        }
    }
};

// 构建空的最小优先队列。
template <typename T, typename TPri, typename THash = std::hash<T>>
auto createEmptyMinPriQueue(int d = 2) {
    return PriQueue<T, TPri, THash>(d, PriQueueTyp::MIN_PRI_QUEUE, std::greater<>{},
                                    std::vector<T>(), std::vector<TPri>());
}

// 构建空的最大优先队列。
template <typename T, typename TPri, typename THash = std::hash<T>>
auto createEmptyMaxPriQueue(int d = 2) {
    return PriQueue<T, TPri, THash>(d, PriQueueTyp::MAX_PRI_QUEUE, std::less<>{}, std::vector<T>(),
                                    std::vector<TPri>());
}

// 由元素序列和对应优先级构造队列。
template <typename T, typename TPri, typename THash = std::hash<T>, typename TElements,
          typename TPriorities>
auto buildMinPriQueue(int d, TElements&& elements, TPriorities&& priorities) {
    return PriQueue<T, TPri, THash>(d, PriQueueTyp::MIN_PRI_QUEUE, std::greater<>{},
                                    std::forward<TElements>(elements),
                                    std::forward<TPriorities>(priorities));
}

// 由元素序列和对应优先级构造队列。
template <typename T, typename TPri, typename THash = std::hash<T>, typename TElements,
          typename TPriorities>
auto buildMaxPriQueue(int d, TElements&& elements, TPriorities&& priorities) {
    return PriQueue<T, TPri, THash>(d, PriQueueTyp::MAX_PRI_QUEUE, std::less<>{},
                                    std::forward<TElements>(elements),
                                    std::forward<TPriorities>(priorities));
}
}
