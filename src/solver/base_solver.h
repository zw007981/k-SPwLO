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

// k-SPwLO query.
struct Query {
    // 用路径规划起始点，目标点，路径数量和相似度阈值初始化Query。
    explicit Query(NodeID _src_node, NodeID _tgt_node, int _k, double _theta)
        : src_node(_src_node)
        , tgt_node(_tgt_node)
        , k(_k)
        , theta(_theta)
    {
    }
    // 以string的形式返回query的信息（方便后续打印）。
    std::string getInfoInStr(const MapInterface& map) const
    {
        std::ostringstream info;
        info << "k-SPwLO query: " << std::setprecision(3)
             << "source node " << map.getNodeInfo(src_node)
             << " --> target node " << map.getNodeInfo(tgt_node)
             << ", k = " << k << ", similarity threshold = " << theta << ".";
        return info.str();
    }

    // 路径规划起始点。
    NodeID src_node;
    // 路径规划目标点。
    NodeID tgt_node;
    // 寻找至多k条路径。
    int k;
    // 路径之间的相似度阈值。
    double theta;
};

using Solution = std::vector<Path>;

// 基础求解器类。
class BaseSolver {
public:
    virtual ~BaseSolver() = default;
    // 根据query寻找若干条符合条件的路径。
    virtual Solution findKShortestPaths(const Query& query) = 0;
    // 返回此求解器的种类。
    SolverType getSolverType() const { return typ_; };

protected:
    // 检测输入的合法性，如果不合法则抛出异常。
    static void checkInput(const Query& query, const MapInterface& map);
    // 检查path是否符合Lemma2，即与已有solution的相似度必须都小于theta。
    static bool checkLemma2(const Path& path, const Solution& solution, double theta);
    // 检查path是否符合Lemma2，即与newly recommended path的相似度必须小于theta。
    static bool checkLemma2(const Path& path, const Path& newly_rec_path, double theta);
    // 检查lhs是否符合Lemma3，即lhs < solution rhs。
    static bool checkLemma3(const Path& lhs, const Path& rhs, const Solution& solution);
    // 移除queue中不符合isValid函数的路径。
    template <typename TFunc>
    static void removeInvalidPath(DAryHeap<Path>& queue, TFunc&& isValid)
    {
        auto valid_path = std::vector<Path>();
        for (const auto& path : queue.getAll()) {
            if (isValid(path)) {
                valid_path.push_back(path);
            }
        }
        if (valid_path.size() != queue.size()) {
            queue = buildMinDHeap<Path>(2, valid_path);
        }
    }

protected:
    // 此求解器的种类。
    SolverType typ_ { SolverType::UNDEFINED };
};
}