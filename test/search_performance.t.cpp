#include <gtest/gtest.h>

#include <array>

#include "../src/map/edge_filter.h"
#include "../src/solver/a_star_solver.h"
#include "../src/solver/exact_solver/one_pass_solver.h"
#include "../src/solver/solver.h"
#include "weighted_graph_fixture.hpp"

namespace k_spwlo::test_graph {
// 构造单向链，可追加孤立点来区分访问量和图规模。
GraphData chain(int length, int isolated = 0) {
    GraphData data{length + isolated, {}};
    data.edges.reserve(length);
    for (int node = 1; node < length; ++node) {
        data.edges.emplace_back(node - 1, node, 1);
    }
    return data;
}

// 同层到达同一点的前缀全部等长，不能丢弃或两两比较。
TEST(SearchPerformance, EqualBuckets) {
    constexpr int WIDTH = 7;
    GraphData data{WIDTH * WIDTH, {}};
    data.edges.reserve(2 * data.count);
    for (int node = 0; node < data.count; ++node) {
        if ((node + 1) % WIDTH != 0) {
            data.edges.emplace_back(node, node + 1, 1);
        }
        if (node + WIDTH < data.count) {
            data.edges.emplace_back(node, node + WIDTH, 1);
        }
    }
    WeightedGraph graph(data);
    for (const auto& name : {"MultiPass", "OnePassPlus"}) {
        auto solver = Solver::Create(name, graph);
        const auto paths = solver->findKShortestPaths(data.query());
        EXPECT_EQ(costs(paths), (std::vector<double>{12, 12, 12}));
        EXPECT_EQ(solver->stats().dominated, 0U);
        EXPECT_EQ(solver->stats().dominance_checks, 0U);
        EXPECT_EQ(paths, solver->findKShortestPaths(data.query()));
    }
}

// 仅能汇入目标的小数长链与源点隔离，三个求解器均无需扫描后缀。
TEST(SearchPerformance, DisconnectedSuffix) {
    auto data = chain(512, 1);
    data.edges.back() = {510, 511, 0.1};
    data.edges.emplace_back(512, 511, 1);
    WeightedGraph graph(data);
    for (const auto& name : {"MultiPass", "OnePassPlus", "SVPPlus"}) {
        auto solver = Solver::Create(name, graph);
        EXPECT_EQ(costs(solver->findKShortestPaths(Query(512, 511, 2, 1))), std::vector<double>{1});
        EXPECT_EQ(solver->stats().suffix_steps, 0U);
    }
}

// 候选不变时只扫描一次重叠，跨搜索重置量不随孤立点增长。
TEST(SearchPerformance, Bridges) {
    for (int isolated : {0, 4096}) {
        WeightedGraph graph(chain(128, isolated));
        auto solver = Solver::Create("ESX", graph);
        EXPECT_EQ(costs(solver->findKShortestPaths(Query(0, 127, 2, 1))), std::vector<double>{127});
        const auto& stats = solver->stats();
        EXPECT_EQ(stats.restored, 127U);
        EXPECT_EQ(stats.overlap_scans, 1U);
        EXPECT_EQ(stats.workspace_searches, stats.local_searches + stats.attempts.size());
        EXPECT_GT(stats.reset_nodes, 0U);
        EXPECT_LE(stats.reset_nodes, stats.workspace_searches * 128);
    }
}

// 单链上从未出现的节点不会成环，真正的回边仍应拦截。
TEST(SearchPerformance, ParentChecks) {
    auto data = chain(1024);
    WeightedGraph graph(data);
    data.edges.emplace_back(1022, 1, 1);
    WeightedGraph cyclic(data);
    for (const auto& name : {"OnePass", "MultiPass", "OnePassPlus"}) {
        auto solver = Solver::Create(name, graph);
        const Query query(0, 1023, 2, 1);
        EXPECT_EQ(costs(solver->findKShortestPaths(query)), std::vector<double>{1023});
        EXPECT_EQ(solver->stats().parent_visits, 0U);
        auto other = Solver::Create(name, cyclic);
        EXPECT_EQ(costs(other->findKShortestPaths(query)), std::vector<double>{1023});
        EXPECT_GT(other->stats().cycles, 0U);
    }
}

// 可选连通性剪枝不修改原始单次搜索基线和同代价出队顺序。
TEST(SearchPerformance, DeadBranches) {
    WeightedGraph graph(
        {6, {{0, 5, 1}, {0, 1, 2}, {0, 2, 2}, {1, 3, 1}, {2, 3, 1}, {0, 4, 1}, {4, 5, 1}}});
    OnePassSolver baseline(graph);
    OnePassSolver filtered(graph, true);
    const Query query(0, 5, 3, 0.5);
    const auto result = baseline.findKShortestPaths(query);
    EXPECT_EQ(filtered.findKShortestPaths(query), result);
    EXPECT_LT(filtered.stats().pushed, baseline.stats().pushed);
    EXPECT_EQ(filtered.stats().unreachable, 2U);
    EXPECT_EQ(baseline.stats().unreachable, 0U);
    graph.removeEdge(4, 5);
    EXPECT_EQ(filtered.findKShortestPaths(query), baseline.findKShortestPaths(query));
}

// 复用工作区的局部搜索须与独立点对入口选出相同的并列路径。
TEST(SearchPerformance, ReusePointSearch) {
    for (int number = 1; number <= 8; ++number) {
        const auto data = fixture(number);
        WeightedGraph graph(data);
        PointSearch workspace(graph);
        for (int source = 0; source < data.count; ++source) {
            for (int target = 0; target < data.count; ++target) {
                EXPECT_EQ(workspace.findPath(source, target),
                          AStarSolver::FindPath(source, target, graph));
            }
        }
        graph.removeNode(1);
        EXPECT_EQ(workspace.findPath(0, 3), AStarSolver::FindPath(0, 3, graph));
        graph.recoverNode(1);
        EXPECT_EQ(workspace.findPath(0, 3), AStarSolver::FindPath(0, 3, graph));
    }
}

// 统计只读底图的邻接读取，检查禁边后只使相应起点的缓存失效。
class AdjacencyGraph : public WeightedGraph {
public:
    // 用两条等长路线检查切换及恢复。
    AdjacencyGraph() : WeightedGraph(fixture(8)) {}
    // 每次透传出邻接时记录起点。
    std::vector<NodeID> getOutNodes(NodeID node) const override {
        ++reads.at(node);
        return Map::getOutNodes(node);
    }
    // 底图各点实际被读取的次数。
    mutable std::array<size_t, 4> reads{};
};

// 同一图上重复试删，未改动的起点只需读取一次邻接和权重。
TEST(SearchPerformance, NeighborReuse) {
    AdjacencyGraph graph;
    EdgeFilter view(graph);
    PointSearch search(view);
    EXPECT_EQ(search.findPath(0, 3), (std::deque<int>{0, 1, 3}));
    ASSERT_TRUE(view.removeEdge(1, 3));
    EXPECT_EQ(search.findPath(0, 3), (std::deque<int>{0, 2, 3}));
    view.recoverEdge(1, 3);
    EXPECT_EQ(search.findPath(0, 3), (std::deque<int>{0, 1, 3}));
    EXPECT_EQ(graph.reads[0], 1U);
    EXPECT_EQ(graph.reads[1], 3U);
}
}
