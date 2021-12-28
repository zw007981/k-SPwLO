#include <memory>

#include "map/map.h"
#include "solver/multi_pass_solver.h"
#include "utils/logger/LogSetting.h"

using k_SPwLO::NodeID;

void run_solver(NodeID src_id, NodeID dst_id);

int main(int argc, char* argv[])
{
    run_solver(0, 56);
    return 0;
}

void run_solver(NodeID src_id, NodeID dst_id)
{
    using k_SPwLO::BaseSolver;
    using k_SPwLO::Map;
    using k_SPwLO::MultiPassSolver;
    // 日志打印设置。
    LogSetting log_setting("../log/k_SPwLO", "k_SPwLO", 4096);
    logging::LoggingSetup(log_setting);
    // 初始化求解器。
    std::string map_file_path = "../data/map_example.txt";
    auto map = std::make_shared<Map>(map_file_path);
    auto solver = std::make_shared<MultiPassSolver>(*map);
    // 求解并打印结果。
    auto solution = solver->findKShortestPaths(src_id, dst_id, 3, 0.666);
    for (const auto& path : solution) {
        LOG(logging::info) << path.getInfoOfPath(*map);
    }
}