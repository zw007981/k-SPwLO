#include "solver.h"

using k_SPwLO::Solver;

Solver::Solver(const std::string& config_file_path)
{
    // 进行日志打印相关设置。
    LogSetting log_setting("../log", "k_SPwLO", 4096);
    logging::LoggingSetup(log_setting);
    // 读取配置文件。
    nlohmann::json config_file = nlohmann::json::parse(std::ifstream(config_file_path));
    LOG(logging::info) << "存储于" << config_file_path << "的配置文件读取完成。";
    // 初始化地图和求解器。
    this->map = std::make_shared<Map>(config_file.at("MapFilePath"));
    if (config_file.at("Solver") == "MultiPass") {
        this->solver = std::shared_ptr<BaseSolver>(new MultiPassSolver { *map });
    } else if (config_file.at("Solver") == "SVPPlus") {
        this->solver = std::shared_ptr<BaseSolver>(new SVPPlusSolver { *map });
    } else if (config_file.at("Solver") == "OnePassPlus") {
        this->solver = std::shared_ptr<BaseSolver>(new OnePassPlusSolver { *map });
    } else {
        this->solver = std::shared_ptr<BaseSolver>(new MultiPassSolver { *map });
    }
    // 读取运行求解器求解时所需的参数。
    this->src_id = config_file.at("SrcID");
    this->dst_id = config_file.at("DstID");
    this->k = config_file.at("K");
    this->theta = config_file.at("Theta");
}

void Solver::runSolver()
{
    auto solution = solver->findKShortestPaths(src_id, dst_id, k, theta);
    LOG(logging::info) << "路径规划结果：";
    for (const auto& path : solution) {
        LOG(logging::info) << path.getInfoOfPath(*map);
    }
}