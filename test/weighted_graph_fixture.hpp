#pragma once

#include <random>
#include <set>
#include <tuple>

#include "../src/map/map.h"
#include "../src/solver/base_solver.h"

namespace k_spwlo::test_graph {
using Edges = std::vector<std::tuple<NodeID, NodeID, double>>;
// 手工图只给出有向边，论文图另补反向边。
struct GraphData {
    // 节点数包含孤立点。
    int count;
    // 独立于 Boost 图的原始边表。
    Edges edges;
    // 默认使用末节点作为终点。
    Query query() const { return Query(0, count - 1, 3, theta); }
    // 第四张图选更严格的阈值。
    double theta = 0.5;
    // 由测试明确指定的过滤节点。
    std::set<NodeID> removed_nodes{};
    // 由测试明确指定的过滤边。
    std::set<EdgeID> removed_edges{};
};
// 返回指定编号的手工图，未知编号抛异常。
inline GraphData fixture(int number) {
    switch (number) {
        case 1: {
            Edges edges{{0, 1, 6}, {0, 2, 4}, {0, 3, 3}, {1, 3, 2}, {1, 6, 6}, {2, 3, 3},
                        {2, 4, 5}, {3, 4, 5}, {3, 5, 3}, {4, 5, 1}, {4, 6, 2}, {5, 6, 2}};
            const auto count = edges.size();
            edges.reserve(2 * count);
            for (size_t index = 0; index < count; ++index) {
                const auto [from, to, cost] = edges[index];
                edges.emplace_back(to, from, cost);
            }
            return {7, std::move(edges)};
        }
        case 2:
            return {4, {{0, 1, 10}, {0, 2, 1}, {2, 1, 1}, {1, 3, 1}, {0, 3, 5}}};
        case 3:
            return {4, {{0, 3, 1}, {0, 2, 5}, {0, 1, 1}, {1, 2, 1}, {2, 3, 1}}};
        case 4:
            return {4, {{0, 1, 1}, {1, 3, 7}, {1, 2, 6}, {2, 3, 3}, {0, 2, 8}}, 0.25};
        case 5:
            return {4, {{0, 1, 1}, {1, 3, 1}, {1, 2, 1}, {2, 1, 1}}};
        case 6:
            return {6,
                    {{0, 1, 1}, {1, 2, 1}, {2, 5, 1}, {0, 3, 1}, {3, 1, 2}, {2, 4, 1}, {4, 5, 2}}};
        case 7:
            return {4, {{0, 1, 1}, {1, 3, 1}, {1, 2, 1}, {2, 3, 1}}};
        case 8:
            return {4, {{0, 1, 1}, {0, 2, 1}, {1, 3, 1}, {2, 3, 1}}};
        default:
            throw std::out_of_range("未知测试图");
    }
}
// 按种子生成有回边和孤立点可能的有向图。
inline GraphData randomGraph(unsigned seed) {
    std::mt19937 engine(seed);
    GraphData data{std::uniform_int_distribution<int>(4, 7)(engine), {}};
    data.edges.reserve(data.count * (data.count - 1));
    for (int from = 0; from < data.count; ++from) {
        for (int to = 0; to < data.count; ++to) {
            if (from != to && std::bernoulli_distribution(0.3)(engine)) {
                data.edges.emplace_back(from, to, std::uniform_int_distribution<int>(1, 9)(engine));
            }
        }
    }
    return data;
}
// 以显式权重构造生产地图，所有坐标相同保证零启发。
class WeightedGraph : public Map {
public:
    // 按原始边表及过滤记录建图。
    explicit WeightedGraph(const GraphData& data) {
        for (int node = 0; node < data.count; ++node) {
            addNode(0, 0);
        }
        for (const auto& [from, to, weight] : data.edges) {
            addEdge(from, to, weight);
        }
        for (auto node : data.removed_nodes) {
            removeNode(node);
        }
        for (auto [from, to] : data.removed_edges) {
            removeEdge(from, to);
        }
    }
    // 公开建边操作以测试异常输入。
    using Map::addEdge;
};
// 提取发现顺序下的路径代价，禁止排序。
inline std::vector<double> costs(const Solution& solution) {
    std::vector<double> result;
    result.reserve(solution.size());
    for (const auto& path : solution) {
        result.emplace_back(path.getCost());
    }
    return result;
}
}
