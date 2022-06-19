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
    std::unique_ptr<MapInterface> map;
    std::shared_ptr<BaseSolver> solver;
    // 起点坐标。
    NodeID src_id;
    // 终点坐标。
    NodeID dst_id;
    // 希望求解的路径的数量。
    int k;
    // The similarity threshold.
    double theta;
};
}