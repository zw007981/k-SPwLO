#include <benchmark/benchmark.h>

#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#include "../src/solver/exact_solver/one_pass_solver.h"
#include "../src/solver/solver.h"
#include "../src/util/logger/logger.hpp"
#include "../test/check_solution.hpp"
#include "../test/weighted_graph_fixture.hpp"

namespace k_spwlo::bench {
namespace {
// 同一场景的算法共享只读地图，注册后一直持有到测量结束。
using Graph = std::shared_ptr<const MapInterface>;

// 按接受顺序列出代价，路径不足时也显示请求数量。
std::string describe(const Solution& paths, int requested) {
    std::ostringstream label;
    label << "paths=" << paths.size() << "/" << requested << "  costs=[";
    for (size_t index = 0; index < paths.size(); ++index) {
        if (index > 0) {
            label << ", ";
        }
        label << paths[index].getCost();
    }
    label << "]";
    return label.str();
}

// 仅在显式请求时输出地图规模及最后一次查询的搜索统计。
void reportStats(benchmark::State& state, const MapInterface& graph, const SearchStats& stats) {
    auto& counters = state.counters;
    counters["nodes"] = graph.getNumNodes();
    counters["edges"] = graph.getNumEdges();
    counters["trees"] = stats.trees;
    counters["global"] = stats.global_searches;
    counters["local"] = stats.local_searches;
    counters["rounds"] = stats.rounds;
    counters["pushed"] = stats.pushed;
    counters["popped"] = stats.popped;
    counters["dominated"] = stats.dominated;
    counters["overlap"] = stats.overlap;
    counters["stale"] = stats.stale;
    counters["peak"] = stats.peak;
    counters["candidates"] = stats.candidates;
    counters["edge_pushes"] = stats.edge_pushes;
    counters["edge_pops"] = stats.edge_pops;
    counters["attempts"] = stats.attempts.size();
    counters["restored"] = stats.restored;
    counters["dominance_checks"] = stats.dominance_checks;
    counters["suffix_steps"] = stats.suffix_steps;
    counters["overlap_scans"] = stats.overlap_scans;
    counters["parent_visits"] = stats.parent_visits;
    counters["workspace_searches"] = stats.workspace_searches;
    counters["reset_nodes"] = stats.reset_nodes;
    counters["unreachable"] = stats.unreachable;
}

// 每种算法在同一查询上预热并校验，计时循环只测重复求解。
void measure(benchmark::State& state, const std::string& method, const MapInterface& graph,
             const Query& query, bool show_stats) {
    std::unique_ptr<BaseSolver> solver;
    if (method == "OnePassFiltered") {
        solver = std::make_unique<OnePassSolver>(graph, true);
    } else {
        solver = Solver::Create(method, graph);
    }
    const auto expected = solver->findKShortestPaths(query);
    if (!CheckSolution::IsSolutionValid(query, expected, graph)) {
        throw std::logic_error(method + " failed solution validation");
    }
    if (method == "OnePassFiltered" && expected != OnePassSolver(graph).findKShortestPaths(query)) {
        throw std::logic_error("OnePass filtering changed the paths");
    }
    // 算法所需的建树及局部搜索均计时，静态地图在循环外复用。
    Solution result;
    for (auto _ : state) {
        result = solver->findKShortestPaths(query);
        benchmark::DoNotOptimize(result);
    }
    // 计时结束后再比较路径、格式化标签和提取计数。
    if (result != expected) {
        throw std::logic_error(method + " returned different paths on replay");
    }
    state.SetLabel(describe(result, query.k));
    if (show_stats) {
        reportStats(state, graph, solver->stats());
    }
}

// 先按场景再按算法注册，便于逐行对比和按名称筛选。
void compare(const std::string& dataset, const Graph& graph, const Query& query, bool show_stats,
             bool include_filtered = false) {
    std::ostringstream prefix;
    prefix << dataset << "/" << query.src_node << "-" << query.tgt_node << "/k" << query.k
           << "/theta" << std::fixed << std::setprecision(2) << query.theta << "/";
    const auto add = [&](const std::string& method) {
        const auto name = prefix.str() + method;
        const auto run = [graph, query, method, show_stats](benchmark::State& state) {
            measure(state, method, *graph, query, show_stats);
        };
        benchmark::RegisterBenchmark(name.c_str(), run)->Unit(benchmark::kMicrosecond);
    };
    for (const auto& method : {"OnePass", "MultiPass", "OnePassPlus", "SVPPlus", "ESX"}) {
        add(method);
    }
    if (include_filtered) {
        add("OnePassFiltered");
    }
}

// 保留原有随机种子、参数组合和手工图，完整对照时统一注册。
void registerSmallGraphs(bool show_stats) {
    for (unsigned seed = 0; seed < 32; ++seed) {
        const auto data = test_graph::randomGraph(seed);
        const auto graph = std::make_shared<test_graph::WeightedGraph>(data);
        for (int limit : {1, 3, 5}) {
            for (double theta : {0.25, 0.5, 1.0}) {
                compare("Random" + std::to_string(seed), graph,
                        Query(0, data.count - 1, limit, theta), show_stats);
            }
        }
    }
    for (int number = 1; number <= 8; ++number) {
        const auto data = test_graph::fixture(number);
        compare("Fixture" + std::to_string(number),
                std::make_shared<test_graph::WeightedGraph>(data), data.query(), show_stats);
    }
}

// 在框架的帮助信息前说明项目自带的参数。
void printHelp() {
    std::cout << "bench_solver [--full | map_file] [--stats] [Google Benchmark options]\n"
              << "  Default   Compare five solvers on four example queries.\n"
              << "  --full    Run the original 1485 cases, including random graphs.\n"
              << "  map_file  Compare paths from 0 to 66, including filtered OnePass.\n"
              << "  --stats   Include graph sizes and search counters.\n\n";
    benchmark::PrintDefaultHelp();
}

// 框架先处理标准选项，剩余参数选择完整清单、统计或外部地图。
void registerCases(int argc, char* argv[]) {
    bool full = false;
    bool show_stats = false;
    std::string map_file;
    for (int index = 1; index < argc; ++index) {
        const std::string option = argv[index];
        if (option == "--full") {
            full = true;
        } else if (option == "--stats") {
            show_stats = true;
        } else if (map_file.empty() && !option.empty() && option.front() != '-') {
            map_file = option;
        } else {
            throw std::invalid_argument("Unexpected argument " + option);
        }
    }
    const auto graph = std::make_shared<Map>();
    if (!map_file.empty()) {
        if (full) {
            throw std::invalid_argument("Use either --full or a map file");
        }
        graph->loadMapFromFile(map_file);
        compare("Custom", graph, Query(0, 66, 3, 0.5), show_stats, true);
        return;
    }
    graph->loadMapFromFile(KSP_DATA_DIR "/map_example.txt");
    if (full) {
        registerSmallGraphs(show_stats);
    }
    compare("Example", graph, Query(0, 66, 3, 0.5), show_stats);
    if (!full) {
        // 分别收紧阈值、增加请求条数，再对照另一对端点。
        compare("Example", graph, Query(0, 66, 3, 0.25), show_stats);
        compare("Example", graph, Query(0, 66, 5, 0.5), show_stats);
        compare("Example", graph, Query(0, 88, 4, 0.5), show_stats);
    }
}
}
}

// 关闭业务日志，保留框架的筛选、重复测量和文件导出功能。
int main(int argc, char* argv[]) {
    el::Loggers::reconfigureAllLoggers(el::ConfigurationType::Enabled, "false");
    benchmark::Initialize(&argc, argv, k_spwlo::bench::printHelp);
    int status = 0;
    try {
        k_spwlo::bench::registerCases(argc, argv);
        if (benchmark::RunSpecifiedBenchmarks() == 0) {
            status = 1;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    benchmark::Shutdown();
    return status;
}
