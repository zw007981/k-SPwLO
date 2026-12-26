#pragma once

#include "../map/map_interface.h"
#include "../solver/a_star_solver.h"
#include "path.h"

namespace k_spwlo {
// 边e和prio(e)组成的结构体，用于ESX算法。
struct EdgeWithPrio {
    // 默认空记录，供延迟赋值。
    EdgeWithPrio() = default;
    // 根据有向边和当前过滤图计算优先级。
    explicit EdgeWithPrio(EdgeID edge, const MapInterface& map) : edge_(edge) { calPriority(map); }
    // 以两个端点指定待评分边。
    explicit EdgeWithPrio(NodeID src_id, NodeID dst_id, const MapInterface& map)
        : edge_(std::make_pair(src_id, dst_id)) {
        calPriority(map);
    }
    // 仅比较有向边标识。
    bool operator==(const EdgeWithPrio& rhs) const { return this->edge_ == rhs.edge_; }
    // 优先级并列时按端点编号对排序。
    bool operator<(const EdgeWithPrio& rhs) const {
        if (this->prio_ != rhs.prio_) {
            return this->prio_ < rhs.prio_;
        } else {
            return this->edge_ < rhs.edge_;
        }
    }
    // 建堆时复用当前过滤视图对应的点对工作区。
    EdgeWithPrio(EdgeID edge, const MapInterface& map, PointSearch& workspace) : edge_(edge) {
        calPriority(map, workspace);
    }
    // 在同一过滤视图中复用搜索内存，重新统计当前边通过次数。
    void calPriority(const MapInterface& map, PointSearch& workspace);
    // 计算边的优先级。
    void calPriority(const MapInterface& map);
    // 地图中的边。
    EdgeID edge_;
    // 边的优先级。
    size_t prio_{0};
    // 本轮计算使用的局部最短路次数。
    size_t searches_ = 0;
};
}
