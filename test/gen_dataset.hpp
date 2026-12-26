#pragma once

#include <random>

#include "../src/solver/base_solver.h"

namespace k_spwlo {
class DatasetGenerator {
public:
    // 在可通行节点上按种子生成指定数量查询，零也可复现。
    static std::vector<Query> GenDataset(size_t count, const MapInterface& map, unsigned seed = 0) {
        std::vector<NodeID> nodes;
        nodes.reserve(map.getNumNodes());
        for (size_t node = 0; node < map.getNumNodes(); ++node) {
            if (!map.isNodeRemoved(node)) {
                nodes.emplace_back(node);
            }
        }
        if (nodes.empty() && count > 0) {
            throw std::invalid_argument("没有可查询端点");
        }
        std::mt19937 engine(seed);
        std::vector<Query> queries;
        queries.reserve(count);
        for (size_t index = 0; index < count; ++index) {
            std::uniform_int_distribution<size_t> pick(0, nodes.size() - 1);
            const auto source = nodes[pick(engine)];
            const auto target = nodes[pick(engine)];
            const auto limit = std::uniform_int_distribution<int>(5, 14)(engine);
            queries.emplace_back(source, target, limit,
                                 std::uniform_int_distribution<int>(20, 79)(engine) * 0.01);
        }
        return queries;
    }
};
}
