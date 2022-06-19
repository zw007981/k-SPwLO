#pragma once

#include <stdexcept>

#include "../map/map_interface.h"
#include "../util/logger/easylogging++.h"
#include "../util/path.h"

namespace k_SPwLO {
// 求解器的种类。
enum class SolverType {
    UNDEFINED,
    ONE_PASS,
    MULTI_PASS,
    SVP_PLUS,
    ESX
};

// 基础求解器类。
class BaseSolver {
public:
    virtual ~BaseSolver() = default;
    // 寻找至多k条起始于src id，终止于dst id且互相之间相似度不大于theta的路径。
    virtual std::vector<Path> findKShortestPaths(NodeID src_node, NodeID tgt_node, int k, double theta) = 0;
    // 检测输入的合法性，如果不合法则抛出异常。
    void checkInput(NodeID src_node, NodeID tgt_node, int k, double theta, const MapInterface& map) const;
    // 将输入信息打印到日志中。
    void printInputInfo(NodeID src_node, NodeID tgt_node, int k, double theta, const MapInterface& map) const;
    // 返回此求解器的种类。
    SolverType getSolverType() const { return typ_; };

protected:
    // 此求解器的种类。
    SolverType typ_ { SolverType::UNDEFINED };
};
}