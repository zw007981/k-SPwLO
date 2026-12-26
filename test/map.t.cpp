#include <gtest/gtest.h>

#include <fstream>

#include "../src/solver/search_label.h"
#include "../src/solver/solver.h"
#include "temporary_config.hpp"
#include "weighted_graph_fixture.hpp"

namespace k_spwlo::test_graph {
// 方向、端点和边过滤相互独立，恢复端点不恢复边。
TEST(Map, Filter) {
    WeightedGraph graph({2, {{0, 1, 1}, {1, 0, 2}}});
    EXPECT_TRUE(graph.removeEdge(0, 1));
    EXPECT_FALSE(graph.removeEdge(0, 1));
    EXPECT_TRUE(graph.isEdgeExist(0, 1));
    EXPECT_TRUE(graph.getInNodes(1).empty());
    EXPECT_EQ(graph.getEdgeCost(1, 0), 2);
    EXPECT_TRUE(graph.removeNode(1));
    EXPECT_FALSE(graph.removeNode(1));
    EXPECT_TRUE(graph.getOutNodes(1).empty());
    EXPECT_TRUE(graph.getInNodes(0).empty());
    graph.recoverNode(1);
    EXPECT_TRUE(graph.getOutNodes(0).empty());
    graph.recoverEdge(0, 1);
    EXPECT_EQ(graph.getInNodes(1), std::vector<int>{0});
}

// 非正权、非有限权和同向平行边不能进入图。
TEST(Map, Invalid) {
    WeightedGraph graph({2, {{0, 1, 1}}});
    EXPECT_THROW(graph.addEdge(0, 1, 2), std::invalid_argument);
    EXPECT_THROW(graph.addEdge(-1, 1, 2), std::invalid_argument);
    for (double weight : {0., -1., std::nan(""), std::numeric_limits<double>::infinity()}) {
        EXPECT_THROW(graph.addEdge(1, 0, weight), std::invalid_argument);
    }
}

// 批量构造也要检查重复节点，拼接失败不得部分更新。
TEST(Path, SimpleOnly) {
    WeightedGraph graph(fixture(5));
    EXPECT_THROW(Path({0, 1, 2, 1, 3}, graph), std::invalid_argument);
    Path prefix({0, 1}, graph);
    const Path suffix({1, 2}, graph);
    prefix.append(suffix, graph);
    EXPECT_THROW(prefix.append(Path({2, 1, 3}, graph), graph), std::invalid_argument);
    EXPECT_EQ(prefix, Path({0, 1, 2}, graph));
    EXPECT_TRUE(prefix.containsEdge({1, 2}));
    EXPECT_FALSE(prefix.containsEdge({2, 2}));
    graph.removeEdge(1, 2);
    EXPECT_THROW(Path({1, 2}, graph), std::invalid_argument);
}

// 极小正权可以作分母，共享边有方向，分母固定为已选路径。
TEST(Path, Directed) {
    WeightedGraph graph({2, {{0, 1, 0.0001}, {1, 0, 1}}});
    Path tiny({0, 1}, graph);
    EXPECT_EQ(tiny.getSimilarity(tiny), 1);
    EXPECT_EQ(tiny.getSimilarity(Path({1, 0}, graph)), 0);
    WeightedGraph fork(fixture(7));
    Path longer({0, 1, 2, 3}, fork);
    Path shorter({0, 1, 3}, fork);
    EXPECT_EQ(longer.getSimilarity(shorter), 0.5);
    EXPECT_EQ(shorter.getSimilarity(longer), 1.0 / 3);
}

// 无出边行的结束符不属于目标字段，两类换行等价。
TEST(Map, LineEndings) {
    const TemporaryConfig file;
    for (const auto& newline : {"\n", "\r\n"}) {
        std::ofstream(file.path()) << "0,0:1,0" << newline << "1,0:" << newline;
        Map graph;
        graph.loadMapFromFile(file.path().string());
        EXPECT_EQ(graph.getOutNodes(0), std::vector<NodeID>{1});
        EXPECT_TRUE(graph.getOutNodes(1).empty());
    }
}

// 两端坐标都应完整解析，拒绝非有限数和多余字符。
TEST(Map, MalformedCoordinate) {
    const TemporaryConfig file;
    for (const auto& line : {"0,0:1oops,0", "0,0:1,0x", "0oops,0:1,0", "0,0:nan,0"}) {
        std::ofstream(file.path()) << line << "\n1,0:\n";
        Map graph;
        EXPECT_THROW(graph.loadMapFromFile(file.path().string()), std::invalid_argument);
    }
}

// 自定义图谎报端点存在，仍须在下标访问前拒绝。
class SparseGraph : public WeightedGraph {
public:
    // 继承显式建图方法。
    using WeightedGraph::WeightedGraph;
    // 编号九超出节点总数对应的范围。
    bool isNodeExist(NodeID node) const override { return node == 9 || Map::isNodeExist(node); }
    // 邻接表也可能错误地引用稀疏编号。
    std::vector<NodeID> getOutNodes(NodeID) const override { return {9}; }
    // 反向搜索同样不能将越界邻居用作下标。
    std::vector<NodeID> getInNodes(NodeID) const override { return {9}; }
};

// 即使同点查询不会进入搜索，也要校验编号范围。
TEST(Map, DenseIds) {
    SparseGraph graph({2, {}});
    EXPECT_FALSE(graph.isNodeAvailable(9));
    EXPECT_THROW(ShortestPathTree(0, true, graph), std::invalid_argument);
    EXPECT_THROW(ShortestPathTree(1, false, graph), std::invalid_argument);
    Solution accepted;
    SearchStats stats;
    PrefixSearch search(graph, Query(0, 1, 2, 1), accepted, stats, true);
    EXPECT_THROW(search.next(), std::invalid_argument);
    EXPECT_THROW(Solver::Create("OnePass", graph)->findKShortestPaths(Query(9, 9, 1, 1)),
                 std::invalid_argument);
}

// 大出度索引必须在扩容、预过滤及恢复后仍按有向端点查权。
TEST(Map, StarIndex) {
    WeightedGraph graph({1025, {}});
    for (int node = 1; node <= 1024; ++node) {
        graph.addEdge(0, node, node);
        if (node == 5) {
            EXPECT_TRUE(graph.removeEdge(0, node));
        }
    }
    EXPECT_EQ(graph.getOutNodes(0).size(), 1023U);
    EXPECT_TRUE(graph.isEdgeRemoved(0, 5));
    EXPECT_FALSE(graph.isEdgeExist(5, 0));
    EXPECT_THROW(graph.addEdge(0, 5, 1), std::invalid_argument);
    graph.recoverEdge(0, 5);
    const auto nodes = graph.getOutNodes(0);
    ASSERT_EQ(nodes.size(), 1024U);
    for (int node = 1; node <= 1024; ++node) {
        EXPECT_EQ(nodes[node - 1], node);
        EXPECT_EQ(graph.getEdgeCost(0, node), node);
    }
}
}
