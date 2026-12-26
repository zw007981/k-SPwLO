#include "../src/solver/exact_solver/one_pass_solver.h"

#include <gtest/gtest.h>

#include "simple_path_oracle.hpp"

namespace k_spwlo::test_graph {
// 只用重叠剪枝，八张图必须逐轮最优且仅初始化一次。
TEST(OnePass, Exact) {
    for (int number = 1; number <= 8; ++number) {
        auto data = fixture(number);
        WeightedGraph graph(data);
        OnePassSolver solver(graph);
        const auto result = solver.findKShortestPaths(data.query());
        EXPECT_TRUE(exact(data, data.query(), result));
        EXPECT_EQ(solver.stats().rounds, 1U);
        EXPECT_EQ(solver.stats().dominated, 0U);
        if (number == 4) {
            EXPECT_GT(solver.stats().invalidated_goals, 0U);
        }
    }
}
}
