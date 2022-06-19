#pragma once

#include <iomanip>
#include <stdexcept>

#include "../container/heap.hpp"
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

using Solution = std::vector<Path>;

// 基础求解器类。
class BaseSolver {
public:
    virtual ~BaseSolver() = default;
    // 寻找至多k条起始于src id，终止于dst id且互相之间相似度不大于theta的路径。
    virtual Solution findKShortestPaths(NodeID src_node, NodeID tgt_node, int k, double theta) = 0;
    // 返回此求解器的种类。
    SolverType getSolverType() const { return typ_; };

protected:
    // 检测输入的合法性，如果不合法则抛出异常。
    static void checkInput(NodeID src_node, NodeID tgt_node, int k, double theta, const MapInterface& map);
    // 将输入信息打印到日志中。
    static void printInputInfo(NodeID src_node, NodeID tgt_node, int k, double theta, const MapInterface& map);
    // 检查path是否符合Lemma2，即与已有solution的相似度必须都小于theta。
    static bool checkLemma2(const Path& path, const Solution& solution, double theta);
    // 检查path是否符合Lemma2，即与newly recommended path的相似度必须小于theta。
    static bool checkLemma2(const Path& path, const Path& newly_rec_path, double theta);
    // 检查lhs是否符合Lemma3，即lhs < solution rhs。
    static bool checkLemma3(const Path& lhs, const Path& rhs, const Solution& solution);
    // 移除queue中不符合isValid函数的路径。
    template <typename T, typename TFunc>
    static void removeInvalidPath(T& queue, TFunc&& isValid)
    {
        auto new_queue = createEmptyMinDHeap<Path>();
        for (const auto& path : queue.getAll()) {
            if (isValid(path)) {
                new_queue.push(path);
            }
        }
        queue = std::move(new_queue);
    }

protected:
    // 此求解器的种类。
    SolverType typ_ { SolverType::UNDEFINED };
};
}