#pragma once

#include <cmath>
#include <iomanip>
#include <limits>
#include <stdexcept>

#include "../container/heap.hpp"
#include "../map/map_interface.h"
#include "../util/path.h"

namespace k_spwlo {
// 求解器的种类。
enum class SolverType {
    // 未指定。
    UNDEFINED,
    // 单次精确搜索。
    ONE_PASS,
    // 单次双剪枝。
    ONE_PASS_PLUS,
    // 重启式双剪枝。
    MULTI_PASS,
    // 双树经由点。
    SVP_PLUS,
    // 迭代禁边。
    ESX
};

// 一次路径查询的四个输入参数。
struct Query {
    // 用路径规划起始点，目标点，路径数量和相似度阈值初始化Query。
    explicit Query(NodeID source, NodeID target, int limit, double threshold)
        : src_node(source), tgt_node(target), k(limit), theta(threshold) {}
    // 以string的形式返回query的信息（方便后续打印）。
    std::string getInfoInStr(const MapInterface& map) const {
        std::ostringstream info;
        info << "k-SPwLO query: source node " << map.getNodeInfo(src_node) << " --> target node "
             << map.getNodeInfo(tgt_node) << ", k = " << k << ", similarity threshold = "
             << std::setprecision(std::numeric_limits<double>::max_digits10) << theta << ".";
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

// 每次查询独立统计，避免用日志推断搜索行为。
struct SearchStats {
    // 实际执行的标签支配判定数。
    size_t dominance_checks = 0;
    // 为排除环访问的父链节点数。
    size_t parent_visits = 0;
    // 反向松弛逐边重算的后缀边数。
    size_t suffix_steps = 0;
    // ESX 为选择违规堆计算的共享权重次数。
    size_t overlap_scans = 0;
    // ESX 辅助搜索的实际执行次数。
    size_t workspace_searches = 0;
    // ESX 辅助搜索复用内存时重置的节点数。
    size_t reset_nodes = 0;
    // 因无法到达终点而跳过的备选前缀数。
    size_t unreachable = 0;
    // 全图最短路树数量。
    size_t trees = 0;
    // 全局起终点搜索次数。
    size_t global_searches = 0;
    // 边优先级使用的局部点对搜索次数。
    size_t local_searches = 0;
    // 前缀队列初始化次数。
    size_t rounds = 0;
    // 前缀入队数。
    size_t pushed = 0;
    // 前缀出队数。
    size_t popped = 0;
    // 因重复节点排除的前缀或拼接。
    size_t cycles = 0;
    // 超过或达到重叠阈值的前缀或候选。
    size_t overlap = 0;
    // 被支配的标签数，包含反向淘汰。
    size_t dominated = 0;
    // 出队时已失效的项数。
    size_t stale = 0;
    // 刷新时丢弃的排队终点。
    size_t invalidated_goals = 0;
    // 前缀堆峰值。
    size_t peak = 0;
    // 生成的完整替代候选数。
    size_t candidates = 0;
    // 加入边堆的元素数。
    size_t edge_pushes = 0;
    // 包含跳过项的弹出总数。
    size_t edge_pops = 0;
    // 因断路恢复的边数。
    size_t restored = 0;
    // 按尝试顺序记录删边，便于复现实验。
    std::vector<EdgeID> attempts;
    // 经由点的双树距离和，负一表示不参与候选构造。
    std::vector<double> via_costs;
};

class BaseSolver {
public:
    // 允许工厂按基类所有权释放求解器。
    virtual ~BaseSolver() = default;
    // 在当前可通行图上按发现顺序返回至多 k 条路径。
    virtual Solution findKShortestPaths(const Query& query) = 0;
    // 返回实际算法类型。
    SolverType getSolverType() const { return type_; }
    // 统计量仅反映最近一次查询。
    const SearchStats& stats() const { return stats_; }
    // 比较共享权重与阈值乘积，length 必须是已选路径长度。
    // 按传入的二进制数值严格比较，不允许中间舍入改变等号。
    static constexpr bool WithinLimit(double shared, double length, double theta) {
        if (!(length > 0 && theta > 0 && theta <= 1 && shared >= 0) || shared >= length) {
            return false;
        }
        if (shared == 0) {
            return true;
        }
        const double limit = theta * length;
        if (shared != limit) {
            return shared < limit;
        }
        // 仅乘积舍入到共享量时需要取残差。先归一化避免次正规下溢。
        int theta_exponent = 0;
        int length_exponent = 0;
        const double fraction = std::frexp(theta, &theta_exponent);
        const double scale = std::frexp(length, &length_exponent);
        const double normalized = std::ldexp(shared, -theta_exponent - length_exponent);
        return std::fma(fraction, scale, -normalized) > 0;
    }
    // 所有已选路径都必须通过严格重叠检查。
    static bool Accepts(const Path& path, const Solution& solution, double theta);
    // 使用已选路径作分母，禁止以零代价路径参与判断。
    static bool Accepts(const Path& path, const Path& accepted, double theta);

protected:
    // 借用调用方地图，查询中不改变其过滤状态。
    BaseSolver(const MapInterface& map, SolverType type) : map_(map), type_(type) {}
    // 重置统计并验证查询参数。
    void begin(const Query& query);
    // 初始化点对搜索，处理同点和不可达。
    Solution initial(const Query& query);
    // 非法参数统一抛出标准异常。
    static void CheckInput(const Query& query, const MapInterface& map);
    // 同一末端下检查真实前缀代价与共享权重。
    static bool Dominates(const Path& left, const Path& right, const Solution& solution);
    // 按谓词过滤完整路径堆，供调用方批量清理。
    template <typename TFunc>
    static void RemoveInvalidPath(DAryHeap<Path>& queue, TFunc&& valid) {
        std::vector<Path> kept;
        kept.reserve(queue.size());
        const auto& paths = queue.getAll();
        std::copy_if(paths.begin(), paths.end(), std::back_inserter(kept),
                     std::forward<TFunc>(valid));
        if (kept.size() != queue.size()) {
            queue = buildMinDHeap<Path>(2, std::move(kept));
        }
    }

protected:
    // 外部静态图。
    const MapInterface& map_;
    // 配置类型。
    SolverType type_;
    // 本次运行计数。
    SearchStats stats_;
};
}
