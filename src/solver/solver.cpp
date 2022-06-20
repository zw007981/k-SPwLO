#include "solver.h"

using k_SPwLO::Solver;

Solver::Solver(const std::string& config_file_path)
{
    // 读取配置文件。
    nlohmann::json config_file = nlohmann::json::parse(std::ifstream(config_file_path));
    LOG(INFO) << "Successfully loaded config from file: " << config_file_path;
    // 初始化地图和求解器。
    map_ = std::unique_ptr<MapInterface>(new Map());
    map_->loadMapFromFile(config_file.at("MapFilePath"));
    if (config_file.at("Solver") == "OnePass") {
        this->solver_ = std::unique_ptr<BaseSolver>(new OnePassSolver { *map_ });
    } else if (config_file.at("Solver") == "MultiPass") {
        this->solver_ = std::unique_ptr<BaseSolver>(new MultiPassSolver { *map_ });
    } else if (config_file.at("Solver") == "SVPPlus") {
        this->solver_ = std::unique_ptr<BaseSolver>(new SVPPlusSolver { *map_ });
    } else {
        this->solver_ = std::unique_ptr<BaseSolver>(new MultiPassSolver { *map_ });
    }
    // 读取运行求解器求解时所需的参数。
    this->src_node_ = config_file.at("SrcID");
    this->tgt_node_ = config_file.at("DstID");
    this->k_ = config_file.at("K");
    this->theta_ = config_file.at("Theta");
}

void Solver::runSolver()
{
    auto query = Query(src_node_, tgt_node_, k_, theta_);
    auto solution = solver_->findKShortestPaths(query);
    LOG(INFO) << query.getInfoInStr(*map_);
    LOG(INFO) << "Query result:";
    for (const auto& path : solution) {
        LOG(INFO) << path.getInfoOfPath(*map_);
    }
}