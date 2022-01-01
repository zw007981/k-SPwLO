#pragma once

#include <cmath>
#include <string>

namespace k_SPwLO {
// 节点坐标数据结构。
struct Position {
    Position() = default;
    explicit Position(double _x, double _y)
        : x(_x)
        , y(_y)
    {
    }
    Position(const Position& another)
        : x(another.x)
        , y(another.y)
    {
    }
    // 得到距离另外一个节点的Manhattan距离。
    double getManhattanDistance(const Position& another) const;
    // 转化为std::string以方便后续打印。
    std::string toString() const;
    // x坐标。
    double x { 0.0 };
    // y坐标。
    double y { 0.0 };
};
}
