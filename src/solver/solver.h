#pragma once

#include <memory>
#include <string>

#include "../visualization/solution_plotter.h"
#include "base_solver.h"

namespace k_spwlo {
// 将配置解析、算法选择和输出分开，便于同图对照。
class Solver {
public:
    // 使用随项目提供的配置。
    Solver();
    // 地图路径相对配置目录，绘图路径相对项目根目录。
    explicit Solver(const std::string& config_file_path);
    // 根据配置名称构造求解器，调用者保证地图存活。
    static std::unique_ptr<BaseSolver> Create(const std::string& name, const MapInterface& map);
    // 返回实际构造的算法类型。
    SolverType getSolverType() const { return solver_->getSolverType(); }
    // 执行配置的查询并返回结果。
    Solution solve() { return solver_->findKShortestPaths(query_); }
    // 执行查询并记录节点序列、代价及已启用的绘图结果。
    void runSolver();

protected:
    // 地图必须比引用它的求解器活得更久。
    MapPtr map_;
    // 当前配置唯一选中的算法。
    std::unique_ptr<BaseSolver> solver_;
    // 仅命令行输出使用，不影响纯求解调用。
    PlotOptions plot_options_;
    // 解析后保留查询以支持重跑。
    Query query_{0, 0, 1, 1};
};
}
