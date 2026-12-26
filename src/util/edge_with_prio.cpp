#include "edge_with_prio.h"

namespace k_spwlo {
void EdgeWithPrio::calPriority(const MapInterface& map) {
    PointSearch workspace(map);
    calPriority(map, workspace);
}

void EdgeWithPrio::calPriority(const MapInterface& map, PointSearch& workspace) {
    prio_ = 0;
    searches_ = 0;
    const auto [from, to] = edge_;
    if (!map.isEdgeAvailable(from, to)) {
        return;
    }
    const auto targets = map.getOutNodes(to);
    for (const auto source : map.getInNodes(from)) {
        if (source == to) {
            continue;
        }
        for (const auto target : targets) {
            if (target == from) {
                continue;
            }
            // 每个邻居点对唯一，局部启发必须指向自己的终点。
            ++searches_;
            const auto nodes = workspace.findPath(source, target);
            const auto crosses = [&](NodeID left, NodeID right) {
                return left == from && right == to;
            };
            if (std::adjacent_find(nodes.begin(), nodes.end(), crosses) != nodes.end()) {
                ++prio_;
            }
        }
    }
}
}
