#pragma once

#include <memory>
#include <string>

#include "../map/map.h"
#include "../util/json.hpp"
#include "../util/logger/easylogging++.h"
#include "base_solver.h"
#include "exact_solver/multi_pass_solver.h"
#include "exact_solver/one_pass_solver.h"
#include "heuristic_solver/SVP_plus_solver.h"

namespace k_SPwLO {
class Solver {
public:
    // 利用配置文件初始化求解器。
    Solver(const std::string& config_file_path = "../data/config.json");
    // 运行求解器求解。
    void runSolver();

private:
    // 路径规划时使用的地图。
    std::unique_ptr<MapInterface> map_;
    // 使用的k_SPwLO求解器。
    std::unique_ptr<BaseSolver> solver_;
    // 起点坐标。
    NodeID src_node_ { -1 };
    // 终点坐标。
    NodeID tgt_node_ { -1 };
    // 希望求解的路径的数量。
    int k_ { -1 };
    // The similarity threshold.
    double theta_ { 0.0 };
};
}