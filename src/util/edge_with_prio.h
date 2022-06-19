#pragma once

#include <set>

#include "../map/map_interface.h"
#include "../solver/a_star_solver.h"
#include "path.h"

namespace k_SPwLO {
// 边e和prio(e)组成的结构体，用于ESX算法。
struct EdgeWithPrio {
    EdgeWithPrio() = default;
    explicit EdgeWithPrio(EdgeID edge, const MapInterface& map)
        : edge_(edge)
    {
        calPriority(map);
    }
    explicit EdgeWithPrio(NodeID src_id, NodeID dst_id, const MapInterface& map)
        : edge_(std::make_pair(src_id, dst_id))
    {
        calPriority(map);
    }

    bool operator==(const EdgeWithPrio& rhs) const
    {
        return this->edge_ == rhs.edge_;
    }
    bool operator<(const EdgeWithPrio& rhs) const
    {
        if (this->prio_ != rhs.prio_) {
            return this->prio_ < rhs.prio_;
        } else {
            return this->edge_ < rhs.edge_;
        }
    }
    // 计算边的优先级。
    void calPriority(const MapInterface& map);

    // 地图中的边。
    EdgeID edge_;
    // 边的优先级。
    int prio_ { 0 };
};
}