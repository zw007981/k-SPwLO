#include "../src/solver/heuristic_solver/one_pass_plus_solver.h"

#include <gtest/gtest.h>

#include "simple_path_oracle.hpp"

namespace k_spwlo::test_graph {
// 一次双剪枝不重启，第三张图永久丢掉长度六的分支。
TEST(OnePassPlus, NoRestart) {
    WeightedGraph graph(fixture(3));
    OnePassPlusSolver solver(graph);
    EXPECT_EQ(costs(solver.findKShortestPaths(fixture(3).query())), (std::vector<double>{1, 3}));
    EXPECT_EQ(solver.stats().rounds, 1U);
    EXPECT_GT(solver.stats().dominated, 0U);
    EXPECT_GT(solver.stats().stale, 0U);
}

// 两个终点同时在堆，新维度必须使长度十一的候选失效。
TEST(OnePassPlus, Refresh) {
    WeightedGraph graph(fixture(4));
    OnePassPlusSolver solver(graph, false);
    EXPECT_EQ(costs(solver.findKShortestPaths(fixture(4).query())), (std::vector<double>{8, 10}));
    EXPECT_GT(solver.stats().invalidated_goals, 0U);
}
}
