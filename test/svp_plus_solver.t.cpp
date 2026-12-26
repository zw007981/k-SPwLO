#include "../src/solver/heuristic_solver/SVP_plus_solver.h"

#include <gtest/gtest.h>

#include "simple_path_oracle.hpp"

namespace k_spwlo::test_graph {
// 只使用两棵树，候选耗尽时不调用点对搜索补齐。
TEST(SVPPlus, Via) {
    for (int number : {1, 3, 5, 8}) {
        const auto data = fixture(number);
        WeightedGraph graph(data);
        SVPPlusSolver solver(graph);
        const auto result = solver.findKShortestPaths(data.query());
        EXPECT_TRUE(CheckSolution::IsSolutionValid(data.query(), result, graph));
        EXPECT_EQ(solver.stats().trees, 2U);
        EXPECT_EQ(solver.stats().global_searches, 0U);
        if (number == 1) {
            EXPECT_EQ(solver.stats().via_costs.at(4), 9);
            EXPECT_EQ(result, (Solution{Path({0, 3, 5, 6}, graph), Path({0, 3, 1, 6}, graph),
                                        Path({0, 2, 4, 6}, graph)}));
            EXPECT_EQ(costs(result), (std::vector<double>{8, 11, 11}));
        }
        if (number == 3) {
            EXPECT_EQ(costs(result), (std::vector<double>{1, 3}));
        }
        if (number == 5) {
            EXPECT_EQ(solver.stats().cycles, 1U);
            EXPECT_EQ(result.size(), 1U);
        }
        if (number == 8) {
            EXPECT_EQ(costs(result), (std::vector<double>{2, 2}));
        }
    }
}

// 较短拼接成环后仍应继续接受另一条完整路径。
TEST(SVPPlus, SkipCycle) {
    auto data = fixture(5);
    data.count = 6;
    data.edges.reserve(data.edges.size() + 3);
    data.edges.emplace_back(0, 4, 2);
    data.edges.emplace_back(4, 3, 3);
    data.edges.emplace_back(0, 5, 1);
    WeightedGraph graph(data);
    SVPPlusSolver solver(graph);
    EXPECT_EQ(costs(solver.findKShortestPaths(Query(0, 3, 3, 0.5))), (std::vector<double>{2, 5}));
    EXPECT_EQ(solver.stats().cycles, 1U);
    // 经由点一与首条路径重复，只有二和四需要拼接。
    EXPECT_EQ(solver.stats().candidates, 2U);
    EXPECT_EQ(solver.stats().via_costs.at(1), 2);
}

// 分段相加和沿途累加不同时，先验收真实长度较短的路径。
TEST(SVPPlus, Rounding) {
    WeightedGraph graph(
        {5, {{0, 4, 0.1}, {0, 1, 0.1}, {1, 2, 0.2}, {2, 4, 0.3}, {0, 3, 0.3}, {3, 4, 0.3}}});
    SVPPlusSolver solver(graph);
    const auto result = solver.findKShortestPaths(Query(0, 4, 3, 1));
    EXPECT_EQ(result,
              (Solution{Path({0, 4}, graph), Path({0, 3, 4}, graph), Path({0, 1, 2, 4}, graph)}));
}

// 两棵树在单链上完全一致，额外经由点不应重复读取整条路径。
class ChainGraph : public WeightedGraph {
public:
    // 使用计数包装实际的边权查询。
    using WeightedGraph::WeightedGraph;
    // 记录建树、恢复与校验所用的读边次数。
    double getEdgeCost(NodeID from, NodeID to) const override {
        ++reads;
        return Map::getEdgeCost(from, to);
    }
    // 确定性的工作量指标，不依赖运行机器。
    mutable size_t reads = 0;
};

// 两次建树和首次路径恢复只需要线性数量的边权访问。
TEST(SVPPlus, SharedChain) {
    GraphData data{256, {}};
    data.edges.reserve(data.count - 1);
    for (int node = 1; node < data.count; ++node) {
        data.edges.emplace_back(node - 1, node, 1);
    }
    ChainGraph graph(data);
    SVPPlusSolver solver(graph);
    EXPECT_EQ(costs(solver.findKShortestPaths(data.query())), std::vector<double>{255});
    EXPECT_LE(graph.reads, 4 * data.edges.size());
    EXPECT_EQ(solver.stats().trees, 2U);
}

// 按手工前驱和后继拼接，再用原始边表枚举核对简单性及共享量。
Solution fixedVia(const GraphData& data, const Query& query, const WeightedGraph& graph,
                  const std::vector<NodeID>& parent, const std::vector<NodeID>& successor) {
    const auto routes = enumerate(data, query);
    const auto forward = [&](NodeID node) {
        std::deque<NodeID> path;
        for (; node != -1; node = parent.at(node)) {
            path.push_front(node);
        }
        return path;
    };
    Solution accepted;
    accepted.reserve(query.k);
    accepted.emplace_back(forward(query.tgt_node), graph);
    // 独立枚举不含成环或不可达的拼接，按真实代价、经由点排序。
    std::vector<std::tuple<double, NodeID, size_t>> ordered;
    ordered.reserve(data.count);
    for (NodeID via = 0; via < data.count; ++via) {
        if (via == query.src_node || via == query.tgt_node) {
            continue;
        }
        auto path = forward(via);
        for (NodeID node = successor.at(via); node != -1; node = successor.at(node)) {
            path.emplace_back(node);
        }
        const auto found = std::find_if(routes.begin(), routes.end(),
                                        [&](const Route& route) { return route.nodes == path; });
        if (found != routes.end()) {
            ordered.emplace_back(found->length, via, std::distance(routes.begin(), found));
        }
    }
    std::sort(ordered.begin(), ordered.end());
    for (const auto& key : ordered) {
        const auto& route = routes.at(std::get<2>(key));
        if (accepted.size() < static_cast<size_t>(query.k) &&
            eligible(route, accepted, query.theta)) {
            accepted.emplace_back(route.nodes, graph);
        }
    }
    return accepted;
}

// 固定两套树，分别覆盖并列、重复、重叠超限和成环后继续。
TEST(SVPPlus, IndependentTrees) {
    const auto paper = fixture(1);
    const WeightedGraph graph(paper);
    EXPECT_EQ(
        SVPPlusSolver(graph).findKShortestPaths(paper.query()),
        fixedVia(paper, paper.query(), graph, {-1, 3, 0, 0, 5, 3, 5}, {3, 6, 4, 5, 6, 6, -1}));
    auto data = fixture(5);
    data.count = 5;
    data.edges.reserve(data.edges.size() + 2);
    data.edges.emplace_back(0, 4, 2);
    data.edges.emplace_back(4, 3, 3);
    const WeightedGraph cycle(data);
    const Query query(0, 3, 3, 0.5);
    EXPECT_EQ(SVPPlusSolver(cycle).findKShortestPaths(query),
              fixedVia(data, query, cycle, {-1, 0, 1, 1, 0}, {1, 3, 1, -1, 3}));
}
}
