#include "../src/solver/a_star_solver.h"

#include <gtest/gtest.h>

#include <fstream>

#include "../src/container/shortest_path_tree.h"
#include "simple_path_oracle.hpp"
#include "temporary_config.hpp"

namespace k_spwlo::test_graph {
// 降键后绕行必须早于直达目标出队，包括微小改善。
TEST(AStar, DecreaseKey) {
    WeightedGraph graph(fixture(2));
    EXPECT_EQ(AStarSolver::FindPath(0, 3, graph), (std::deque<int>{0, 2, 1, 3}));
    graph.removeEdge(2, 1);
    EXPECT_EQ(AStarSolver::FindPath(0, 3, graph), (std::deque<int>{0, 3}));
    graph.recoverEdge(2, 1);
    EXPECT_EQ(AStarSolver::FindPath(0, 3, graph).size(), 4U);
    WeightedGraph tiny({3, {{0, 2, 1.0001}, {0, 1, 0.5}, {1, 2, 0.5}}});
    EXPECT_EQ(AStarSolver::FindPath(0, 2, tiny).size(), 3U);
}

// 每个根只应扩展每个可达节点一次，读取路径不触发搜索。
class CountingGraph : public WeightedGraph {
public:
    // 使用相同显式权重夹具。
    using WeightedGraph::WeightedGraph;
    // 统计正向扩展次数并返回原邻接。
    std::vector<NodeID> getOutNodes(NodeID node) const override {
        ++calls;
        return Map::getOutNodes(node);
    }
    // 仅记录搜索访问。
    mutable int calls = 0;
};

// 反向树要取原方向边权，并区分不可达和根节点。
TEST(Tree, Direction) {
    CountingGraph graph({4, {{0, 1, 2}, {1, 0, 5}, {1, 2, 1}}});
    ShortestPathTree forward(0, true, graph);
    EXPECT_EQ(forward.getPathOfNode(2).cost_, 3);
    EXPECT_EQ(graph.calls, 3);
    ShortestPathTree reverse(0, false, graph);
    EXPECT_EQ(reverse.getCostOfNode(1), 5);
    EXPECT_EQ(reverse.getCostOfNode(0), 0);
    EXPECT_EQ(reverse.getCostOfNode(3), -1);
    graph.removeNode(1);
    EXPECT_TRUE(ShortestPathTree(0, true, graph).getPathOfNode(2).empty());
    EXPECT_THROW(ShortestPathTree(1, true, graph), std::invalid_argument);
}

// 全点对距离同时与独立枚举和松弛结果核对。
TEST(Tree, AllPairs) {
    for (unsigned seed = 0; seed < 32; ++seed) {
        const auto data = randomGraph(seed);
        WeightedGraph graph(data);
        for (int root = 0; root < data.count; ++root) {
            ShortestPathTree forward(root, true, graph);
            ShortestPathTree reverse(root, false, graph);
            for (int node = 0; node < data.count; ++node) {
                const auto paths = enumerate(data, Query(root, node, 1, 1));
                const double best = paths.empty() ? -1 : paths.front().length;
                EXPECT_EQ(forward.getCostOfNode(node), best);
                const auto other = distance(graph, node, root);
                EXPECT_EQ(reverse.getCostOfNode(node), std::isfinite(other) ? other : -1);
                const Path path(AStarSolver::FindPath(root, node, graph), graph);
                EXPECT_EQ(path.empty() ? -1 : path.cost_, best);
                const auto outgoing = forward.getPathOfNode(node);
                const auto incoming = reverse.getPathOfNode(node);
                ASSERT_EQ(outgoing.empty(), paths.empty());
                ASSERT_EQ(incoming.empty(), !std::isfinite(other));
                if (!outgoing.empty()) {
                    EXPECT_EQ(outgoing.nodes_.front(), root);
                    EXPECT_EQ(outgoing.back(), node);
                    EXPECT_EQ(outgoing.getCost(), best);
                }
                if (!incoming.empty()) {
                    EXPECT_EQ(incoming.nodes_.front(), node);
                    EXPECT_EQ(incoming.back(), root);
                    EXPECT_EQ(incoming.getCost(), other);
                }
            }
        }
    }
}

// 坐标图的实际边权必须独立于启发值，避免小数加法逆序。
class FractionalGraph : public Map {
public:
    // 直达与绕行的数学长度相同，正向浮点累加略有差异。
    FractionalGraph() {
        addNode(0, 0);
        addNode(.21, 0);
        addNode(.01, 0);
        addNode(.05, 0);
        addEdge(0, 1, .21);
        addEdge(0, 2, .01);
        addEdge(2, 3, .05 - .01);
        addEdge(3, 1, .21 - .05);
    }
};

// 目标编号较小也不能在真实代价更短的绕行之前弹出。
TEST(AStar, FractionalCoordinates) {
    FractionalGraph graph;
    const Path result(AStarSolver::FindPath(0, 1, graph), graph);
    EXPECT_EQ(result.cost_, distance(graph, 0, 1));
    EXPECT_EQ(result.nodes_, (std::deque<int>{0, 2, 3, 1}));
}

// 文件中的小数坐标仍按曼哈顿距离建边，禁用启发不改变边权。
TEST(AStar, FileWeights) {
    const TemporaryConfig temporary;
    std::ofstream(temporary.path()) << "0,0:0.21,0;0.01,0\n0.21,0:\n0.01,0:0.05,0\n0.05,0:0.21,0\n";
    Map graph;
    graph.loadMapFromFile(temporary.path().string());
    EXPECT_EQ(graph.getEdgeCost(0, 1), 0.21);
    EXPECT_EQ(graph.estHeuristicCost(0, 1), 0);
    EXPECT_EQ(AStarSolver::FindPath(0, 1, graph), (std::deque<int>{0, 2, 3, 1}));
}

// 单一后继的非整数链也必须按正向路径的加法顺序报告距离。
TEST(Tree, FractionalSuffix) {
    WeightedGraph graph({5, {{0, 1, 1}, {1, 2, .01}, {2, 3, .05 - .01}, {3, 4, .21 - .05}}});
    const ShortestPathTree reverse(4, false, graph);
    for (int node = 0; node <= 4; ++node) {
        EXPECT_EQ(reverse.getCostOfNode(node), reverse.getPathOfNode(node).getCost());
        EXPECT_EQ(reverse.getCostOfNode(node), distance(graph, node, 4));
    }
}

// 两个竞争后继的逆向和并列，正向累加更短的绕行应胜出。
TEST(Tree, FractionalChoice) {
    FractionalGraph graph;
    const ShortestPathTree reverse(1, false, graph);
    const auto partial = AStarSolver::Search(graph, 1, false, 0);
    EXPECT_EQ(partial.trace(0, false), (std::deque<int>{0, 2, 3, 1}));
    EXPECT_EQ(reverse.getPathOfNode(0).nodes_, (std::deque<int>{0, 2, 3, 1}));
    EXPECT_EQ(reverse.getCostOfNode(0), distance(graph, 0, 1));
}

// 末边为半单位的长链应保持正向代价，且不启用非整数启发。
TEST(Tree, HalfUnitChain) {
    constexpr int COUNT = 16000;
    GraphData data{COUNT, {}};
    data.edges.reserve(COUNT - 1);
    for (int node = 1; node < COUNT; ++node) {
        data.edges.emplace_back(node - 1, node, node == COUNT - 1 ? 0.5 : 1.0);
    }
    const WeightedGraph graph(data);
    const ShortestPathTree reverse(COUNT - 1, false, graph);
    EXPECT_EQ(reverse.lowerBound(0, 0), 0);
    EXPECT_EQ(reverse.getCostOfNode(0), COUNT - 1.5);
    EXPECT_EQ(reverse.getPathOfNode(0).getCost(), reverse.getCostOfNode(0));
}

// 遇到更细的单位时，先前大边也必须纳入精度检查。
TEST(Tree, FineUnitAfterLargeWeight) {
    constexpr double LARGE = 0x1p48;
    const WeightedGraph graph({4, {{0, 1, 0x1p-6}, {1, 2, 0x1p-5}, {2, 3, LARGE}}});
    const ShortestPathTree reverse(3, false, graph);
    EXPECT_EQ(reverse.getCostOfNode(0), LARGE + 0x1p-4);
    EXPECT_EQ(reverse.getCostOfNode(0), reverse.getPathOfNode(0).getCost());
}
}
