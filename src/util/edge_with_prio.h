#pragma once

#include <set>

#include "../map/map_interface.h"
#include "../solver/a_star_solver.h"
#include "path.h"

namespace k_SPwLO {
// 边e和prio(e)组成的结构体，用于ESX算法。
struct EdgeWithPrio {
    EdgeWithPrio() = default;
    explicit EdgeWithPrio(EdgeID _e, const MapInterface& map)
        : e(_e)
    {
        calPriority(map);
    }
    explicit EdgeWithPrio(NodeID src_id, NodeID dst_id, const MapInterface& map)
        : e(std::make_pair(src_id, dst_id))
    {
        calPriority(map);
    }
    EdgeWithPrio(const EdgeWithPrio& another)
        : e(another.e)
        , prio(another.prio)
    {
    }
    bool operator==(const EdgeWithPrio& another) const
    {
        return this->e == another.e;
    }
    bool operator<(const EdgeWithPrio& another) const
    {
        if (this->prio != another.prio) {
            return this->prio < another.prio;
        } else {
            return this->e < another.e;
        }
    }
    // 计算边的优先级。
    void calPriority(const MapInterface& map);
    // 地图中的边。
    EdgeID e;
    // 边的优先级。
    int prio { 0 };
};
}