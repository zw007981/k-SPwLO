#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include "../src/solver/solver.h"
#include "simple_path_oracle.hpp"

namespace k_spwlo::test_graph {
// 五个入口与独立校验器都要区分严格边界两侧的阈值。
void checkBoundary(const GraphData& data, double threshold, bool accept) {
    WeightedGraph graph(data);
    const Query query(0, 3, 2, threshold);
    Solution expected;
    expected.reserve(query.k);
    expected.emplace_back(std::deque<NodeID>{0, 1, 3}, graph);
    if (accept) {
        expected.emplace_back(std::deque<NodeID>{0, 1, 2, 3}, graph);
    }
    EXPECT_TRUE(CheckSolution::IsSolutionValid(query, expected, graph));
    EXPECT_TRUE(exact(data, query, expected));
    for (const auto& name : {"OnePass", "MultiPass", "OnePassPlus", "SVPPlus", "ESX"}) {
        SCOPED_TRACE(name);
        const auto result = Solver::Create(name, graph)->findKShortestPaths(query);
        EXPECT_EQ(result, expected);
        EXPECT_TRUE(CheckSolution::IsSolutionValid(query, result, graph));
        EXPECT_TRUE(exact(data, query, result));
    }
}

// 三分之一向上的相邻值乘三舍入为一，仍须接受第二条。
TEST(OverlapBoundary, RoundedProduct) {
    const GraphData data{4, {{0, 1, 1}, {1, 3, 2}, {1, 2, 1}, {2, 3, 3}}};
    checkBoundary(data, 1.0 / 3, false);
    checkBoundary(data, std::nextafter(1.0 / 3, 1.0), true);
}

// 传入的 0.28 略大于七除以二十五，不能按舍入后的商拒绝。
TEST(OverlapBoundary, RoundedQuotient) {
    const GraphData data{4, {{0, 1, 7}, {1, 3, 18}, {1, 2, 1}, {2, 3, 19}}};
    checkBoundary(data, std::nextafter(0.28, 0.0), false);
    checkBoundary(data, 0.28, true);
}

// 两个近邻阈值的日志须可区分且能读回传入的值。
TEST(OverlapBoundary, QueryLog) {
    WeightedGraph graph(fixture(7));
    for (double theta : {0.33333333333333337, 0.3333333333333334}) {
        const auto info = Query(0, 3, 2, theta).getInfoInStr(graph);
        const auto start = info.rfind(" = ");
        ASSERT_NE(start, std::string::npos);
        EXPECT_EQ(std::stod(info.substr(start + 3)), theta);
    }
}

// 回到源点的回路或无关分支即使溢出也不能遮蔽直达解。
TEST(DistanceBoundary, IrrelevantOverflow) {
    for (const int end : {0, 3}) {
        WeightedGraph graph({4, {{0, 1, 1e308}, {1, end, 1e308}, {0, 2, 1.2e308}}});
        for (const auto& name : {"OnePass", "MultiPass", "OnePassPlus", "SVPPlus", "ESX"}) {
            SCOPED_TRACE(name);
            const auto solver = Solver::Create(name, graph);
            EXPECT_EQ(solver->findKShortestPaths(Query(0, 2, 2, 0.5)),
                      (Solution{Path({0, 2}, graph)}));
        }
    }
}

// 仅有超出表示范围的路径时要明确报错，不可达仍返回空。
TEST(DistanceBoundary, TargetOverflow) {
    WeightedGraph graph({5, {{0, 1, 1e308}, {1, 2, 1e308}, {2, 3, 1}}});
    for (const auto& name : {"OnePass", "MultiPass", "OnePassPlus", "SVPPlus", "ESX"}) {
        SCOPED_TRACE(name);
        const auto solver = Solver::Create(name, graph);
        EXPECT_THROW(solver->findKShortestPaths(Query(0, 3, 1, 1)), std::overflow_error);
        EXPECT_TRUE(solver->findKShortestPaths(Query(0, 4, 1, 1)).empty());
    }
}

// 试删唯一有限路径后只剩溢出路径，仍应交付原有合法结果。
TEST(DistanceBoundary, AlternativeOverflow) {
    const GraphData data{3, {{0, 2, 1}, {0, 1, 1e308}, {1, 2, 1e308}}};
    WeightedGraph graph(data);
    for (const auto& name : {"OnePass", "MultiPass", "OnePassPlus", "SVPPlus", "ESX"}) {
        SCOPED_TRACE(name);
        const auto result = Solver::Create(name, graph)->findKShortestPaths(Query(0, 2, 2, 1));
        EXPECT_EQ(result, (Solution{Path({0, 2}, graph)}));
        EXPECT_TRUE(exact(data, Query(0, 2, 2, 1), result));
    }
}

// ESX 边评分的局部起终点可能只有溢出路径，不影响全局直达解。
TEST(DistanceBoundary, LocalOverflow) {
    WeightedGraph graph({4, {{0, 1, 1}, {2, 0, 1e308}, {1, 3, 1e308}}});
    auto solver = Solver::Create("ESX", graph);
    EXPECT_EQ(solver->findKShortestPaths(Query(0, 1, 2, 1)), (Solution{Path({0, 1}, graph)}));
    EXPECT_EQ(solver->stats().local_searches, 1U);
}

// 首次发现的溢出标记不能抵消后续有限改善或污染其后继。
TEST(DistanceBoundary, FiniteImprovement) {
    WeightedGraph graph(
        {5, {{0, 1, 1e308}, {1, 3, 1e308}, {0, 2, 1.1e308}, {2, 3, 1e307}, {3, 4, 1}}});
    const auto result = Solver::Create("MultiPass", graph)->findKShortestPaths(Query(0, 4, 1, 1));
    EXPECT_EQ(result, (Solution{Path({0, 2, 3, 4}, graph)}));
}

// 共享量与舍入乘积相等时，对照高精度乘法核对不同指数段。
TEST(OverlapBoundary, ExponentRange) {
    using Wide = boost::multiprecision::cpp_bin_float_quad;
    for (int exponent : {-1074, -1050, -1022, -512, -1, 0, 30, 500, 1023}) {
        const auto length = std::ldexp(1.25, exponent);
        for (double theta : {0.28, 1.0 / 3, std::nextafter(1.0 / 3, 1.0), 0.5, 1.0}) {
            const auto product = length * theta;
            for (double shared :
                 {product, std::nextafter(product, 0.0),
                  std::nextafter(product, std::numeric_limits<double>::infinity())}) {
                EXPECT_EQ(BaseSolver::WithinLimit(shared, length, theta),
                          Wide(shared) < Wide(theta) * Wide(length));
            }
        }
    }
}

// 非有限首条不能伪装成空解，过滤断路才允许返回空。
TEST(DistanceBoundary, EmptyResultRequiresDisconnection) {
    GraphData data{4, {{0, 1, 1e308}, {1, 3, 1e308}, {1, 2, 1e308}, {2, 3, 3}}};
    const Query query(0, 3, 2, 1.0 / 3);
    const auto check_empty = [&](bool valid) {
        const WeightedGraph graph(data);
        EXPECT_EQ(CheckSolution::IsSolutionValid(query, {}, graph), valid);
        EXPECT_EQ(exact(data, query, {}), valid);
    };
    check_empty(false);
    // 移除直达后，经过节点二的溢出分支仍可到达目标。
    data.removed_edges.emplace(1, 3);
    check_empty(false);
    data.removed_nodes.emplace(2);
    check_empty(true);
    data.removed_nodes.clear();
    data.removed_edges.emplace(2, 3);
    check_empty(true);
}
}
