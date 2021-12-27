#pragma once

#include <stdexcept>

#include <boost/graph/dijkstra_shortest_paths.hpp>

#include "../map/map.h"
#include "../utils/path.h"

namespace k_SPwLO {
// Dijkstra路径规划算法求解器。
class DijkstraSolver {
public:
    // 生成一条起始于src id终止于dst id的路径，如果路径不存在则返回为空。
    static Path findPath(NodeID src_id, NodeID dst_id, const Map& map);
};
}