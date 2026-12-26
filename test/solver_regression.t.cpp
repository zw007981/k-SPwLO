#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <json.hpp>

#include "../src/solver/exact_solver/multi_pass_solver.h"
#include "../src/solver/solver.h"
#include "gen_dataset.hpp"
#include "simple_path_oracle.hpp"
#include "temporary_config.hpp"

namespace k_spwlo::test_graph {
// 参数包含配置名和真实求解器枚举。
using Algorithm = std::pair<std::string, SolverType>;
class Regression : public testing::TestWithParam<Algorithm> {
protected:
    // 每个算法都要符合公共契约，精确算法还必须证明耗尽。
    void verify(const GraphData& data, const Query& query) {
        WeightedGraph graph(data);
        const auto& [name, type] = GetParam();
        auto solver = Solver::Create(name, graph);
        ASSERT_EQ(solver->getSolverType(), type);
        const auto result = solver->findKShortestPaths(query);
        ASSERT_LE(result.size(), static_cast<size_t>(query.k));
        // 逐个前缀断言，失败时打印第一条违规路径及其位置。
        Solution prefix;
        prefix.reserve(result.size());
        for (const auto& path : result) {
            prefix.emplace_back(path);
            SCOPED_TRACE(testing::Message() << "第 " << prefix.size() << " 条 "
                                            << testing::PrintToString(path.nodes_));
            ASSERT_TRUE(CheckSolution::IsSolutionValid(query, prefix, graph));
            if (type == SolverType::ONE_PASS || type == SolverType::MULTI_PASS) {
                auto current = query;
                current.k = static_cast<int>(prefix.size());
                ASSERT_TRUE(exact(data, current, prefix));
            }
        }
        ASSERT_TRUE(CheckSolution::IsSolutionValid(query, result, graph));
        if (type == SolverType::ONE_PASS || type == SolverType::MULTI_PASS) {
            EXPECT_TRUE(exact(data, query, result)) << "缺解位置 " << result.size() + 1;
        }
        if (type == SolverType::ESX) {
            const auto& stats = solver->stats();
            EXPECT_LE(stats.edge_pops, stats.edge_pushes);
            EXPECT_EQ(std::set<EdgeID>(stats.attempts.begin(), stats.attempts.end()).size(),
                      stats.attempts.size());
        }
        if (type == SolverType::ONE_PASS_PLUS && data.edges == fixture(3).edges) {
            EXPECT_EQ(costs(result), (std::vector<double>{1, 3}));
        }
        // 同一实例运行其他参数后再次查询，结果必须可复现。
        solver->findKShortestPaths(Query(query.tgt_node, query.src_node, 1, 1));
        EXPECT_EQ(result, solver->findKShortestPaths(query));
    }
};

// 随机查询失败时保留种子、原始边表和参数。
TEST_P(Regression, Differential) {
    for (unsigned seed = 0; seed < 32; ++seed) {
        const auto data = randomGraph(seed);
        SCOPED_TRACE(testing::Message() << seed << " " << testing::PrintToString(data.edges));
        for (int limit : {1, 3, 5}) {
            for (double theta : {0.25, 0.5, 1.0}) {
                SCOPED_TRACE(testing::Message() << limit << " " << theta);
                verify(data, Query(0, data.count - 1, limit, theta));
            }
        }
    }
}

// 手工图与等号两侧同时检查工厂行为和允许提前耗尽的边界。
TEST_P(Regression, Fixtures) {
    for (int number = 1; number <= 8; ++number) {
        SCOPED_TRACE(number);
        const auto data = fixture(number);
        verify(data, data.query());
    }
    WeightedGraph graph(fixture(7));
    auto solver = Solver::Create(GetParam().first, graph);
    for (double theta : {0.5, std::nextafter(0.5, 0.0), std::nextafter(0.5, 1.0)}) {
        const auto result = solver->findKShortestPaths(Query(0, 3, 5, theta));
        EXPECT_EQ(result.size(), theta > 0.5 ? 2U : 1U);
    }
}

// 所有入口在空图、同点、断路和非法参数下一致。
TEST_P(Regression, Boundaries) {
    const auto& name = GetParam().first;
    Map empty;
    EXPECT_THROW(Solver::Create(name, empty)->findKShortestPaths(Query(0, 0, 1, 1)),
                 std::invalid_argument);
    WeightedGraph graph({3, {{0, 1, 1}}});
    auto solver = Solver::Create(name, graph);
    for (const auto& query :
         {Query(-1, 0, 1, 1), Query(0, 3, 1, 1), Query(0, 1, 0, 1), Query(0, 1, -1, 1),
          Query(0, 1, 1, -1), Query(0, 1, 1, 0), Query(0, 1, 1, 1.01), Query(0, 1, 1, NAN),
          Query(0, 1, 1, INFINITY)}) {
        EXPECT_THROW(solver->findKShortestPaths(query), std::invalid_argument);
    }
    EXPECT_EQ(solver->findKShortestPaths(Query(0, 0, 3, 1)), Solution{Path({0}, graph)});
    EXPECT_TRUE(solver->findKShortestPaths(Query(1, 2, 3, 1)).empty());
    EXPECT_EQ(solver->findKShortestPaths(Query(0, 1, 1, 1)).size(), 1U);
    graph.removeEdge(0, 1);
    EXPECT_TRUE(solver->findKShortestPaths(Query(0, 1, 3, 1)).empty());
    graph.removeNode(1);
    EXPECT_THROW(solver->findKShortestPaths(Query(0, 1, 1, 1)), std::invalid_argument);
    EXPECT_THROW(solver->findKShortestPaths(Query(1, 0, 1, 1)), std::invalid_argument);
}

// 用独立最短距离和逐边校验复查示例查询与配置映射。
TEST_P(Regression, Config) {
    const auto& [name, type] = GetParam();
    const TemporaryConfig temporary;
    const auto file = temporary.path().string();
    // 配置入口和直接调用共用固定输入，不依赖本地绘图参数。
    const Query query(0, 66, 3, 0.5);
    nlohmann::json config = {
        {"Solver", name},          {"SrcID", query.src_node},
        {"DstID", query.tgt_node}, {"K", query.k},
        {"Theta", query.theta},    {"MapFilePath", KSP_DATA_DIR "/map_example.txt"}};
    std::ofstream(file) << config;
    Solver solver(file);
    EXPECT_EQ(solver.getSolverType(), type);
    Map graph;
    graph.loadMapFromFile(KSP_DATA_DIR "/map_example.txt");
    const auto result = solver.solve();
    EXPECT_TRUE(CheckSolution::IsSolutionValid(query, result, graph));
    EXPECT_EQ(result, Solver::Create(name, graph)->findKShortestPaths(query));
    config.erase("K");
    std::ofstream(file) << config;
    EXPECT_THROW(Solver{file}, std::exception);
    config["K"] = 3;
    config["Solver"] = "Unknown";
    std::ofstream(file) << config;
    EXPECT_THROW(Solver{file}, std::invalid_argument);
}

// 五个工厂名称逐个验证，避免错误名称回落到默认分支。
INSTANTIATE_TEST_SUITE_P(AllSolvers, Regression,
                         testing::Values(Algorithm{"OnePass", SolverType::ONE_PASS},
                                         Algorithm{"MultiPass", SolverType::MULTI_PASS},
                                         Algorithm{"OnePassPlus", SolverType::ONE_PASS_PLUS},
                                         Algorithm{"SVPPlus", SolverType::SVP_PLUS},
                                         Algorithm{"ESX", SolverType::ESX}),
                         [](const auto& info) { return info.param.first; });

// 种子零可重放，空地图拒绝正数量请求。
TEST(Dataset, SeedZero) {
    WeightedGraph graph(fixture(1));
    const auto first = DatasetGenerator::GenDataset(8, graph, 0);
    const auto second = DatasetGenerator::GenDataset(8, graph, 0);
    for (size_t index = 0; index < first.size(); ++index) {
        EXPECT_EQ(first[index].getInfoInStr(graph), second[index].getInfoInStr(graph));
    }
    EXPECT_THROW(DatasetGenerator::GenDataset(1, Map{}), std::invalid_argument);
}

// 极小合法阈值乘以短路径可能下溢，零共享仍应通过。
TEST(RegressionNumeric, Disjoint) {
    WeightedGraph graph({4, {{0, 1, 0.1}, {1, 3, 0.1}, {0, 2, 0.1}, {2, 3, 0.1}}});
    const Query query(0, 3, 2, std::numeric_limits<double>::denorm_min());
    for (const auto& name : {"OnePass", "MultiPass", "OnePassPlus", "SVPPlus", "ESX"}) {
        auto solver = Solver::Create(name, graph);
        const auto result = solver->findKShortestPaths(query);
        ASSERT_LE(result.size(), static_cast<size_t>(query.k));
        EXPECT_EQ(result.size(), 2U);
        EXPECT_TRUE(CheckSolution::IsSolutionValid(query, result, graph));
    }
}

// 最小正权的两倍乘 0.6 仍应严格大于一份最小正权。
TEST(RegressionNumeric, Subnormal) {
    constexpr auto WEIGHT = std::numeric_limits<double>::denorm_min();
    WeightedGraph graph({4, {{0, 1, WEIGHT}, {1, 3, WEIGHT}, {1, 2, WEIGHT}, {2, 3, WEIGHT}}});
    for (const auto& name : {"OnePass", "MultiPass", "OnePassPlus", "SVPPlus", "ESX"}) {
        const auto solver = Solver::Create(name, graph);
        EXPECT_EQ(solver->findKShortestPaths(Query(0, 3, 2, 0.5)).size(), 1U);
        const Query query(0, 3, 2, 0.6);
        const auto result = solver->findKShortestPaths(query);
        ASSERT_LE(result.size(), static_cast<size_t>(query.k));
        EXPECT_EQ(result.size(), 2U) << name;
        EXPECT_TRUE(CheckSolution::IsSolutionValid(query, result, graph));
    }
}

// 反向累加的舍入误差不能让更长的终点提前弹出。
TEST(RegressionNumeric, RoundedBound) {
    const GraphData data{
        6,
        {{0, 5, .01}, {0, 4, .1}, {4, 5, 1.1}, {0, 1, .05}, {1, 2, .05}, {2, 3, .1}, {3, 5, 1.}}};
    WeightedGraph graph(data);
    for (const auto& name : {"OnePass", "MultiPass", "OnePassPlus", "SVPPlus", "ESX"}) {
        const auto solver = Solver::Create(name, graph);
        const auto result = solver->findKShortestPaths(data.query());
        EXPECT_TRUE(CheckSolution::IsSolutionValid(data.query(), result, graph)) << name;
        if (solver->getSolverType() == SolverType::MULTI_PASS) {
            EXPECT_TRUE(exact(data, data.query(), result));
            EXPECT_EQ(result, MultiPassSolver(graph, false).findKShortestPaths(data.query()));
        }
    }
}
}
