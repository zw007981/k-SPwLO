#include "../src/solver/exact_solver/multi_pass_solver.h"

#include <gtest/gtest.h>

#include <limits>

#include "../src/container/shortest_path_tree.h"
#include "../src/solver/exact_solver/one_pass_solver.h"
#include "../src/solver/heuristic_solver/one_pass_plus_solver.h"
#include "simple_path_oracle.hpp"

namespace k_spwlo::test_graph {
// 开关反向距离下界不影响逐轮最优，重启应找回曾被支配的前缀。
TEST(MultiPass, Restart) {
    for (int number = 1; number <= 8; ++number) {
        auto data = fixture(number);
        WeightedGraph graph(data);
        for (bool use_bound : {true, false}) {
            MultiPassSolver solver(graph, use_bound);
            const auto result = solver.findKShortestPaths(data.query());
            EXPECT_TRUE(exact(data, data.query(), result));
            if (number == 3) {
                EXPECT_EQ(costs(result), (std::vector<double>{1, 3, 6}));
                EXPECT_GT(solver.stats().dominated, 0U);
                EXPECT_EQ(solver.stats().rounds, 2U);
            }
            if (number == 5) {
                EXPECT_EQ(solver.stats().rounds, 1U);
            }
            solver.findKShortestPaths(Query(0, 3, 1, 1));
            EXPECT_EQ(solver.stats().rounds, 0U);
        }
    }
}

// 长终点先生成时应等待短终点出队，旧堆项只能跳过。
TEST(MultiPass, Replace) {
    GraphData data{4, {{0, 3, 1}, {0, 1, 1}, {1, 3, 9}, {0, 2, 2}, {2, 3, 1}}};
    WeightedGraph graph(data);
    MultiPassSolver solver(graph, false);
    EXPECT_EQ(costs(solver.findKShortestPaths(data.query())), (std::vector<double>{1, 3, 10}));
    EXPECT_GT(solver.stats().dominated, 0U);
}

// 最大有限前缀再加较大的直达边溢出，分两步绕行仍可表示。
TEST(MultiPass, OverflowingReverseSuffix) {
    constexpr double HALF_MAX = std::numeric_limits<double>::max() / 2;
    const GraphData data{6, {{0, 5, 1.2e292}, {0, 1, 1}, {1, 2, HALF_MAX}, {2, 3, HALF_MAX},
                             {3, 5, 1.2e292}, {3, 4, 8e291}, {4, 5, 8e291}}};
    const WeightedGraph graph(data);
    const Query query(0, 5, 2, 0.5);
    const Solution expected{Path({0, 5}, graph), Path({0, 1, 2, 3, 4, 5}, graph)};
    ASSERT_EQ(expected.back().getCost(), std::numeric_limits<double>::max());
    ASSERT_TRUE(exact(data, query, expected));
    EXPECT_EQ(OnePassSolver(graph).findKShortestPaths(query), expected);
    for (bool use_bound : {false, true}) {
        SCOPED_TRACE(use_bound);
        const auto result = MultiPassSolver(graph, use_bound).findKShortestPaths(query);
        EXPECT_TRUE(exact(data, query, result));
        EXPECT_EQ(result, expected);
    }
}

// 区分树路径溢出、溢出传播、确实无路和非法编号。
TEST(Tree, OverflowBound) {
    const WeightedGraph graph({5, {{0, 1, 1}, {1, 2, 1e308}, {2, 3, 1e308}}});
    const ShortestPathTree reverse(3, false, graph);
    for (NodeID node : {0, 1}) {
        EXPECT_FALSE(reverse.hasFinitePath(node));
        EXPECT_THROW(reverse.getCostOfNode(node), std::overflow_error);
        EXPECT_EQ(reverse.lowerBound(node, 7), 7);
    }
    for (NodeID node : {-1, 4, 5}) {
        EXPECT_EQ(reverse.lowerBound(node, 7), -1);
    }
    EXPECT_EQ(reverse.lowerBound(3, 7), 7);
}

// 域外小数边虽不参与路径拼接，仍决定旧版搜索的并列出队顺序。
TEST(MultiPass, PreserveTiedRoutes) {
    const Query query(0, 5, 3, 0.375);
    const GraphData data{7, {{0, 1, 4}, {0, 2, 1}, {0, 5, 8}, {1, 3, 1},
                             {1, 4, 1}, {2, 3, 4}, {3, 5, 5}, {4, 5, 7}, {6, 5, 0.5}}};
    WeightedGraph graph(data);
    const Path direct({0, 5}, graph);
    const Path via_one({0, 1, 3, 5}, graph);
    const Path via_two({0, 2, 3, 5}, graph);
    const Path last({0, 1, 4, 5}, graph);
    MultiPassSolver exact_solver(graph);
    OnePassPlusSolver single_pass(graph);
    EXPECT_EQ(exact_solver.findKShortestPaths(query), (Solution{direct, via_two, last}));
    EXPECT_EQ(single_pass.findKShortestPaths(query), (Solution{direct, via_two}));
    // 过滤唯一的小数边恢复整数估价，再次启用应恢复原顺序。
    ASSERT_TRUE(graph.removeEdge(6, 5));
    EXPECT_EQ(exact_solver.findKShortestPaths(query), (Solution{direct, via_one}));
    EXPECT_EQ(single_pass.findKShortestPaths(query), (Solution{direct, via_one}));
    graph.recoverEdge(6, 5);
    EXPECT_EQ(exact_solver.findKShortestPaths(query), (Solution{direct, via_two, last}));
}

// 域外安全边后还有小数边，须沿入邻接继续查找并排除无关分量。
TEST(Tree, OffDomainMode) {
    const GraphData data{8, {{0, 1, 2}, {1, 2, 3}, {3, 2, 1}, {4, 3, 1},
                             {3, 4, 1}, {5, 4, 0.1}, {6, 7, 0.1}}};
    WeightedGraph graph(data);
    const std::vector<bool> domain{true, true, true, false, false, false, false, false};
    const auto check_mode = [&](double expected) {
        const ShortestPathTree full(2, false, graph);
        const ShortestPathTree limited(2, graph, domain);
        EXPECT_EQ(full.lowerBound(1, 2), expected);
        EXPECT_EQ(limited.lowerBound(1, 2), expected);
        EXPECT_EQ(limited.getCostOfNode(1), 3);
        EXPECT_EQ(limited.getCostOfNode(3), -1);
        EXPECT_EQ(limited.suffixSteps(), 0U);
    };
    check_mode(2);
    ASSERT_TRUE(graph.removeNode(5));
    check_mode(5);
    graph.recoverNode(5);
    check_mode(2);
}
}
