#include "../src/solver/solver.h"

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <json.hpp>

#include "../src/map/map.h"
#include "check_solution.hpp"
#include "temporary_config.hpp"

namespace k_spwlo::test_solver {
// 最小可达图隔离配置和搜索问题。
class SingleEdge : public Map {
public:
    // 只允许从零到一，方便反向验证无解。
    SingleEdge() {
        addNode(0, 0);
        addNode(1, 0);
        addEdge(0, 1, 1);
    }
};

// 三种原有入口通过基类调用，应匹配真实类型和单边代价。
TEST(Solver, QueryDispatch) {
    SingleEdge graph;
    for (const auto& [name, type] :
         std::vector<std::pair<std::string, SolverType>>{{"MultiPass", SolverType::MULTI_PASS},
                                                         {"OnePassPlus", SolverType::ONE_PASS_PLUS},
                                                         {"SVPPlus", SolverType::SVP_PLUS}}) {
        auto solver = Solver::Create(name, graph);
        EXPECT_EQ(solver->getSolverType(), type);
        const auto result = solver->findKShortestPaths(Query(0, 1, 1, 1));
        ASSERT_EQ(result.size(), 1U);
        EXPECT_EQ(result.front().getCost(), 1);
        EXPECT_TRUE(solver->findKShortestPaths(Query(1, 0, 2, 1)).empty());
        EXPECT_EQ(solver->findKShortestPaths(Query(1, 1, 3, 1)).size(), 1U);
        EXPECT_THROW(solver->findKShortestPaths(Query(0, 1, 0, 1)), std::invalid_argument);
        EXPECT_THROW(solver->findKShortestPaths(Query(0, 1, 1, NAN)), std::invalid_argument);
    }
    EXPECT_THROW(Solver::Create("Unknown", graph), std::invalid_argument);
}

// 从任意工作目录运行默认查询，允许用户切换求解器和地图。
TEST(Solver, DefaultConfig) {
    const std::filesystem::path directory(KSP_DATA_DIR);
    const auto config = nlohmann::json::parse(std::ifstream(directory / "config.json"));
    const auto name = config.at("Solver").get<std::string>();
    Map graph;
    graph.loadMapFromFile((directory / config.at("MapFilePath").get<std::string>()).string());
    // 对照显式选择的算法，核实默认入口使用当前配置。
    Solver solver;
    EXPECT_EQ(solver.getSolverType(), Solver::Create(name, graph)->getSolverType());
    // 独立核对路径和相似度，仅在目标不可达时接受空解。
    const Query query(config.at("SrcID").get<NodeID>(), config.at("DstID").get<NodeID>(),
                      config.at("K").get<int>(), config.at("Theta").get<double>());
    EXPECT_TRUE(CheckSolution::IsSolutionValid(query, solver.solve(), graph));
    // 使用独占目录中的缺失文件，避免误读工作目录里的同名配置。
    const test_graph::TemporaryConfig missing;
    EXPECT_THROW(Solver{missing.path().string()}, std::runtime_error);
}
}
