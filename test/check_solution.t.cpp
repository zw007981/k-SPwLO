#include "check_solution.hpp"

#include <gtest/gtest.h>

#include "weighted_graph_fixture.hpp"

namespace k_spwlo::test_graph {
// 正确首条和空解必须按真实可达性区分，等号必须拒绝。
TEST(CheckSolution, InvalidResults) {
    const auto data = fixture(7);
    WeightedGraph graph(data);
    const auto query = data.query();
    Path first({0, 1, 3}, graph);
    Path second({0, 1, 2, 3}, graph);
    EXPECT_TRUE(CheckSolution::IsSolutionValid(query, {first}, graph));
    EXPECT_FALSE(CheckSolution::IsSolutionValid(query, {}, graph));
    EXPECT_FALSE(CheckSolution::IsSolutionValid(query, {second}, graph));
    EXPECT_FALSE(CheckSolution::IsSolutionValid(query, {first, second}, graph));
    EXPECT_FALSE(CheckSolution::IsSolutionValid(query, {first, first}, graph));
    EXPECT_FALSE(CheckSolution::IsSolutionValid(Query(0, 3, 1, 1), {first, second}, graph));
    first.cost_ = 1;
    EXPECT_FALSE(CheckSolution::IsSolutionValid(query, {first}, graph));
    EXPECT_TRUE(CheckSolution::IsSolutionValid(Query(3, 0, 2, 1), {}, graph));
}

// 首条仍最短，交换两条互不重叠的后续路径只破坏顺序。
TEST(CheckSolution, LaterInversion) {
    WeightedGraph graph({5, {{0, 4, 1}, {0, 1, 1}, {1, 4, 1}, {0, 2, 2}, {2, 4, 1}}});
    const Query query(0, 4, 3, 0.5);
    Solution paths{Path({0, 4}, graph), Path({0, 1, 4}, graph), Path({0, 2, 4}, graph)};
    ASSERT_TRUE(CheckSolution::IsSolutionValid(query, paths, graph));
    std::swap(paths[1], paths[2]);
    EXPECT_FALSE(CheckSolution::IsSolutionValid(query, paths, graph));
}

// 缓存与节点序列都一致，唯有校验图缺少第二条的末边。
TEST(CheckSolution, MissingEdge) {
    auto data = fixture(8);
    WeightedGraph complete(data);
    const Solution paths{Path({0, 1, 3}, complete), Path({0, 2, 3}, complete)};
    ASSERT_TRUE(CheckSolution::IsSolutionValid(data.query(), paths, complete));
    data.edges.pop_back();
    WeightedGraph missing(data);
    EXPECT_FALSE(CheckSolution::IsSolutionValid(data.query(), paths, missing));
}

// 回边真实存在且未复用同一条边，仅重复节点一。
TEST(CheckSolution, RepeatedNode) {
    WeightedGraph graph({4, {{0, 3, 1}, {0, 1, 1}, {1, 2, 1}, {2, 1, 1}, {1, 3, 1}}});
    const Query query(0, 3, 2, 0.5);
    Solution paths{Path({0, 3}, graph), Path({0, 1, 3}, graph)};
    ASSERT_TRUE(CheckSolution::IsSolutionValid(query, paths, graph));
    auto& cycle = paths.back();
    cycle.nodes_ = {0, 1, 2, 1, 3};
    cycle.edge_to_wgt_.emplace(EdgeID{1, 2}, 1);
    cycle.edge_to_wgt_.emplace(EdgeID{2, 1}, 1);
    cycle.cost_ = cycle.heuristic_cost_ = 4;
    EXPECT_FALSE(CheckSolution::IsSolutionValid(query, paths, graph));
}
}
