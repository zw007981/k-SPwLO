#pragma once

#include <queue>

#include "../container/shortest_path_tree.h"
#include "base_solver.h"

namespace k_spwlo {
// 从根沿出边或入边标记所有可达节点，保留过滤后的原始编号。
std::vector<bool> reachableNodes(const MapInterface& map, NodeID root, bool forward);

// 标签编号是追加式数组下标。共享权重维数即结果版本。
struct SearchLabel {
    // 当前末端。
    NodeID node;
    // 父标签编号，根指向自身。
    size_t parent;
    // 源点到末端的真实代价。
    double cost;
    // 每个已接受结果对应一个有向共享权重。
    std::vector<double> shared;
    // 失效只阻止参与搜索，保留父链供后代回溯。
    bool valid = true;
    // 判断是否在同一版本严格支配另一标签。
    bool dominates(const SearchLabel& other) const;
};

// 一次前缀搜索，连续取解时自动同步结果版本。
class PrefixSearch {
public:
    // 复制查询，借用地图、结果、统计和可选反向树。
    // dominance 为真时启用同末端支配剪枝，否则仅检查环与重叠。
    // filter_unreachable 启用独立的反向连通性过滤。
    PrefixSearch(const MapInterface& map, const Query& query, Solution& accepted,
                 SearchStats& stats, bool dominance,
                 std::optional<std::reference_wrapper<const ShortestPathTree>> bound = std::nullopt,
                 bool filter_unreachable = false);
    // 搜至首个有效终点并追加，耗尽返回假。
    bool next();
    // 补齐新结果维度，同时清理队列和支配桶。
    void refresh();

protected:
    // 沿父链判断新节点是否成环。
    bool contains(size_t index, NodeID node) const;
    // 按末端桶排除受支配项，返回新标签能否入队。
    bool retain(const SearchLabel& label);
    // 插入有效标签，堆中只保存代价键和下标。
    void push(SearchLabel label);
    // 从指定父标签沿单条出边增量更新。
    void extend(size_t parent, NodeID next);
    // 沿父链恢复终点的完整路径。
    Path recover(size_t index) const;

protected:
    // 原始图只读访问。
    const MapInterface& map_;
    // 在本轮内固定的查询。
    Query query_;
    // 跨轮共享各结果的有向边索引。
    Solution& accepted_;
    // 跨轮累计计数。
    SearchStats& stats_;
    // 反向树只用作估价，禁用时为空。
    std::optional<std::reference_wrapper<const ShortestPathTree>> bound_;
    // 可选的反向连通性过滤，空向量保留原始枚举。
    std::vector<bool> reachable_;
    // 每个节点首次成为标签的编号，未出现过的点不可能位于父链。
    std::vector<size_t> first_label_;
    // 标签数组只追加，扩容后通过下标重新访问。
    std::vector<SearchLabel> labels_;
    // 按末端分桶，桶内按真实代价非降排列，空数组禁用支配。
    std::vector<std::vector<size_t>> buckets_;
    // 同分按入队序号排序。
    using Key = std::pair<double, size_t>;
    // 堆中允许存在尚未弹出的失效项。
    std::priority_queue<Key, std::vector<Key>, std::greater<>> queue_;
};
}
