#include "../src/solver/search_label.h"

#include <gtest/gtest.h>

#include "weighted_graph_fixture.hpp"

namespace k_spwlo::test_graph {
// 支配只在同末端且同版本下成立，等长和单维劣势均不可剪。
TEST(SearchLabel, Dominance) {
    SearchLabel shorter{1, 0, 1, {0, 1}};
    SearchLabel longer{1, 0, 2, {0, 2}};
    EXPECT_TRUE(shorter.dominates(longer));
    longer.shared[1] = 0;
    EXPECT_FALSE(shorter.dominates(longer));
    longer.shared[1] = 2;
    longer.cost = 1;
    EXPECT_FALSE(shorter.dominates(longer));
    longer.cost = 2;
    longer.node = 2;
    EXPECT_FALSE(shorter.dominates(longer));
    longer.node = 1;
    longer.shared.pop_back();
    EXPECT_FALSE(shorter.dominates(longer));
    shorter.valid = false;
    longer.shared.emplace_back(2);
    EXPECT_FALSE(shorter.dominates(longer));
}

// 标签存储扩容后仍能沿失效父链恢复节点和共享权重。
TEST(SearchLabel, ParentChain) {
    WeightedGraph graph(fixture(1));
    Solution accepted{Path({0, 3, 5, 6}, graph)};
    SearchStats stats;
    const Query query(0, 6, 3, 1);
    accepted.reserve(query.k);
    PrefixSearch search(graph, query, accepted, stats, false);
    ASSERT_TRUE(search.next());
    EXPECT_EQ(accepted.back().cost_, 9);
    ASSERT_TRUE(search.next());
    EXPECT_EQ(accepted.back().cost_, 10);
    EXPECT_GT(stats.pushed, graph.getNumNodes());
    EXPECT_GT(stats.cycles, 0U);
}

// 逐标签重算每一维，包括跨越无效父节点的标签。
class InspectSearch : public PrefixSearch {
public:
    // 允许复用生产队列及搜索逻辑。
    using PrefixSearch::PrefixSearch;
    // 以完整路径逐边扫描为对照，检查桶内版本及共享量。
    void checkLabels() const {
        for (const auto& bucket : buckets_) {
            EXPECT_TRUE(
                std::is_sorted(bucket.begin(), bucket.end(), [&](size_t left, size_t right) {
                    return labels_[left].cost < labels_[right].cost;
                }));
            for (auto index : bucket) {
                const auto& label = labels_.at(index);
                ASSERT_TRUE(label.valid);
                ASSERT_EQ(label.shared.size(), accepted_.size());
                const auto path = recover(index);
                EXPECT_EQ(label.cost, path.getCost());
                for (size_t position = 0; position < accepted_.size(); ++position) {
                    EXPECT_EQ(label.shared[position], path.sharedWeight(accepted_[position]));
                }
            }
        }
    }
    // 人为使根以外的父标签失效，确认子标签仍可回溯。
    void invalidateParent() {
        const auto child = std::find_if(labels_.begin(), labels_.end(), [](const auto& label) {
            return label.parent != 0 && label.valid;
        });
        ASSERT_NE(child, labels_.end());
        const size_t index = std::distance(labels_.begin(), child);
        const auto before = recover(index);
        labels_[child->parent].valid = false;
        EXPECT_EQ(recover(index), before);
    }
};

// 连续两次刷新后，所有有效桶项均有最新结果维度。
TEST(SearchLabel, Versions) {
    WeightedGraph graph(fixture(1));
    const Query query(0, 6, 4, 1);
    Solution accepted{Path({0, 3, 5, 6}, graph)};
    accepted.reserve(query.k);
    SearchStats stats;
    InspectSearch search(graph, query, accepted, stats, true);
    ASSERT_TRUE(search.next());
    search.refresh();
    search.checkLabels();
    ASSERT_TRUE(search.next());
    search.refresh();
    search.checkLabels();
    search.invalidateParent();
}

// 直接连续取解也必须刷新结果版本，避免旧标签缺少新维度。
TEST(SearchLabel, ConsecutiveCalls) {
    WeightedGraph graph(fixture(4));
    Solution accepted{Path({0, 1, 3}, graph)};
    SearchStats stats;
    const auto query = fixture(4).query();
    accepted.reserve(query.k);
    PrefixSearch search(graph, query, accepted, stats, false);
    ASSERT_TRUE(search.next());
    EXPECT_FALSE(search.next());
    EXPECT_GT(stats.invalidated_goals, 0U);
}

// 反向树拒绝不可达的根标签时，空队列可反复查询及刷新。
TEST(SearchLabel, Unreachable) {
    WeightedGraph graph({2, {}});
    Solution accepted;
    SearchStats stats;
    ShortestPathTree tree(1, false, graph);
    PrefixSearch search(graph, Query(0, 1, 2, 1), accepted, stats, true, std::cref(tree));
    EXPECT_FALSE(search.next());
    search.refresh();
    EXPECT_FALSE(search.next());
}
}
