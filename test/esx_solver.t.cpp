#include "../src/solver/heuristic_solver/esx_solver.h"

#include <gtest/gtest.h>

#include "../src/solver/exact_solver/multi_pass_solver.h"
#include "simple_path_oracle.hpp"

namespace k_spwlo::test_graph {
// 首选高优先级边，最后一个堆项产生的路径仍要验收。
TEST(ESX, Deletions) {
    WeightedGraph paper(fixture(1));
    ESXSolver solver(paper);
    EXPECT_EQ(costs(solver.findKShortestPaths(Query(0, 6, 2, 0.5))), (std::vector<double>{8, 10}));
    EXPECT_EQ(solver.stats().attempts, (std::vector<EdgeID>{{3, 5}}));
    WeightedGraph bridge(fixture(6));
    ESXSolver second(bridge);
    EXPECT_EQ(costs(second.findKShortestPaths(fixture(6).query())), (std::vector<double>{3, 7}));
    const auto& stats = second.stats();
    // 第二条路径中两条内边同为一分，起点三先于二。
    EXPECT_EQ(stats.attempts,
              (std::vector<EdgeID>{{1, 2}, {2, 5}, {0, 1}, {3, 1}, {2, 4}, {4, 5}, {0, 3}}));
    EXPECT_EQ(stats.restored, 5U);
    EXPECT_LE(stats.edge_pops, stats.edge_pushes);
    EXPECT_EQ(stats.global_searches, 1 + stats.attempts.size());
    EXPECT_GT(stats.local_searches, 0U);
    EXPECT_EQ(costs(MultiPassSolver(bridge).findKShortestPaths(fixture(6).query())),
              (std::vector<double>{3, 7}));
}

// 先验过滤必须保留，同一实例多次求解不会继承试删记录。
TEST(ESX, Filtered) {
    auto data = fixture(7);
    data.count = 5;
    data.removed_nodes.emplace(4);
    data.removed_edges.emplace(1, 2);
    WeightedGraph graph(data);
    ESXSolver solver(graph);
    for (int repeat = 0; repeat < 2; ++repeat) {
        EXPECT_EQ(costs(solver.findKShortestPaths(Query(0, 3, 4, 0.5))), std::vector<double>{2});
        EXPECT_EQ(solver.stats().restored, 2U);
        EXPECT_TRUE(graph.isNodeRemoved(4));
        EXPECT_TRUE(graph.isEdgeRemoved(1, 2));
        EXPECT_EQ(graph.getInNodes(1), std::vector<int>{0});
        EXPECT_EQ(graph.getOutNodes(1), std::vector<int>{3});
        EXPECT_EQ(distance(graph, 0, 3), 2);
    }
}

// 第二次全局搜索时注入错误，检测试删是否写回调用方。
class ThrowingGraph : public WeightedGraph {
public:
    // 继承原图构造。
    using WeightedGraph::WeightedGraph;
    // 该图两条首选边都不触发局部点对查询。
    std::vector<NodeID> getOutNodes(NodeID node) const override {
        if (node == 0 && ++visits == 2) {
            throw std::runtime_error("模拟重搜异常");
        }
        return Map::getOutNodes(node);
    }
    // 记录源点扩展次数。
    mutable int visits = 0;
};

// 异常传播后地图仍保持调用前的状态。
TEST(ESX, Exception) {
    ThrowingGraph graph(fixture(7));
    graph.removeEdge(1, 2);
    EXPECT_THROW(ESXSolver(graph).findKShortestPaths(fixture(7).query()), std::runtime_error);
    EXPECT_TRUE(graph.isEdgeRemoved(1, 2));
    EXPECT_FALSE(graph.isEdgeRemoved(1, 3));
    EXPECT_EQ(distance(graph, 0, 3), 2);
}

// 两堆都违规时优先取重叠率高者，试删顺序与堆大小无关。
class InspectESX : public ESXSolver {
public:
    // 检查版本内复用的重叠比。
    using ESXSolver::ComputeOverlaps;
    // 将选堆操作暴露给独立测试。
    using ESXSolver::SelectEdge;
};

// 两个违规堆的重叠率分别为二分之一和三分之二。
TEST(ESX, MaxOverlap) {
    WeightedGraph graph({5, {{0, 1, 1}, {1, 4, 1}, {0, 2, 1}, {2, 3, 1}, {3, 4, 1}, {1, 2, 1}}});
    const Solution accepted{Path({0, 1, 4}, graph), Path({0, 2, 3, 4}, graph)};
    const Path candidate({0, 1, 2, 3, 4}, graph);
    EdgeFilter view(graph);
    std::vector<DAryHeap<EdgeWithPrio>> heaps;
    heaps.reserve(2);
    heaps.emplace_back(
        buildMaxDHeap<EdgeWithPrio>(2, std::vector<EdgeWithPrio>{EdgeWithPrio(0, 1, view)}));
    heaps.emplace_back(
        buildMaxDHeap<EdgeWithPrio>(2, std::vector<EdgeWithPrio>{EdgeWithPrio(2, 3, view)}));
    SearchStats stats;
    std::vector<double> ratios;
    ratios.reserve(accepted.size());
    EXPECT_FALSE(InspectESX::ComputeOverlaps(candidate, accepted, 0.5, ratios, stats));
    EXPECT_EQ(InspectESX::SelectEdge(ratios, heaps, view, {}, stats), EdgeID(2, 3));
    EXPECT_EQ(InspectESX::SelectEdge(ratios, heaps, view, {}, stats), EdgeID(0, 1));
    EXPECT_FALSE(InspectESX::SelectEdge(ratios, heaps, view, {}, stats));
}

// 过滤一条捷径和一个有出入边的节点，保留两条可选路径。
GraphData filteredFork() {
    auto data = fixture(8);
    data.count = 5;
    data.edges.reserve(data.edges.size() + 3);
    data.edges.emplace_back(0, 3, 1);
    data.edges.emplace_back(0, 4, 1);
    data.edges.emplace_back(4, 3, 1);
    data.removed_edges.emplace(0, 3);
    data.removed_nodes.emplace(4);
    return data;
}

// 与新图核对所有过滤、入出邻接和可达距离，再共图复跑。
void verifyIsolation(const WeightedGraph& graph, ESXSolver& solver) {
    const WeightedGraph original(filteredFork());
    const Query query(0, 3, 2, 0.5);
    for (NodeID node = 0; node < 5; ++node) {
        EXPECT_EQ(graph.isNodeRemoved(node), original.isNodeRemoved(node));
        EXPECT_EQ(graph.getInNodes(node), original.getInNodes(node));
        EXPECT_EQ(graph.getOutNodes(node), original.getOutNodes(node));
        for (NodeID target = 0; target < 5; ++target) {
            EXPECT_EQ(graph.isEdgeRemoved(node, target), original.isEdgeRemoved(node, target));
        }
    }
    EXPECT_EQ(distance(graph, 0, 3), distance(original, 0, 3));
    const auto expected = ESXSolver(original).findKShortestPaths(query);
    ASSERT_EQ(expected.size(), 2U);
    EXPECT_EQ(solver.findKShortestPaths(query), expected);
    EXPECT_EQ(MultiPassSolver(graph).findKShortestPaths(query),
              MultiPassSolver(original).findKShortestPaths(query));
}

// 首次成功禁边即达到请求条数，提前退出仍要保留原始过滤。
TEST(ESX, EarlyReturnWithFilters) {
    WeightedGraph graph(filteredFork());
    ESXSolver solver(graph);
    ASSERT_EQ(solver.findKShortestPaths(Query(0, 3, 2, 0.5)).size(), 2U);
    EXPECT_EQ(solver.stats().attempts, (std::vector<EdgeID>{{1, 3}}));
    EXPECT_EQ(solver.stats().restored, 0U);
    verifyIsolation(graph, solver);
}

// 在首轮重搜中抛错，原图和同一求解器都可直接复用。
TEST(ESX, RetryAfterException) {
    ThrowingGraph graph(filteredFork());
    ESXSolver solver(graph);
    EXPECT_THROW(solver.findKShortestPaths(Query(0, 3, 2, 0.5)), std::runtime_error);
    EXPECT_EQ(solver.stats().attempts, (std::vector<EdgeID>{{1, 3}}));
    verifyIsolation(graph, solver);
}
}
