#include "solver.h"

#include <easylogging++.h>

#include <filesystem>
#include <fstream>
#include <json.hpp>
#include <limits>

#include "../map/map.h"
#include "exact_solver/multi_pass_solver.h"
#include "exact_solver/one_pass_solver.h"
#include "heuristic_solver/SVP_plus_solver.h"
#include "heuristic_solver/esx_solver.h"
#include "heuristic_solver/one_pass_plus_solver.h"

namespace k_spwlo {
Solver::Solver() : Solver(KSP_DATA_DIR "/config.json") {}

Solver::Solver(const std::string& config_file_path) : map_(std::make_unique<Map>()) {
    std::ifstream input(config_file_path);
    if (!input) {
        throw std::runtime_error("无法打开配置文件 " + config_file_path);
    }
    const auto config = nlohmann::json::parse(input);
    // 禁止浮点截断和整数回绕改变查询。
    const auto integer = [&](const std::string& field) {
        const auto& value = config.at(field);
        if (!value.is_number_integer() || value.get<double>() > std::numeric_limits<int>::max() ||
            value.get<double>() < std::numeric_limits<int>::min()) {
            throw std::invalid_argument("无效整数字段 " + field);
        }
        return value.get<int>();
    };
    query_ =
        Query(integer("SrcID"), integer("DstID"), integer("K"), config.at("Theta").get<double>());
    const auto directory = std::filesystem::path(config_file_path).parent_path();
    map_->loadMapFromFile((directory / config.at("MapFilePath").get<std::string>()).string());
    solver_ = Create(config.at("Solver").get<std::string>(), *map_);
    // 未设置绘图的旧配置保持原有行为。
    if (config.contains("Visualization")) {
        const auto& plot = config.at("Visualization");
        plot_options_.enabled = plot.value("Enable", true);
        if (!plot_options_.enabled) {
            return;
        }
        const auto output = plot.value("OutputDirectory", std::string("output"));
        if (output.empty()) {
            throw std::invalid_argument("SVG output directory cannot be empty");
        }
        // 相对目录锚定项目根目录，绝对路径保留调用方的选择。
        const auto root = std::filesystem::path(KSP_DATA_DIR).parent_path();
        plot_options_.directory = (root / output).lexically_normal();
        plot_options_.show_node_id = plot.value("ShowNodeID", false);
        plot_options_.show_direction = plot.value("ShowDirection", true);
        plot_options_.show_overlap_matrix = plot.value("ShowOverlapMatrix", true);
        plot_options_.show_individual_paths = plot.value("ShowIndividualPaths", true);
        plot_options_.auto_zoom = plot.value("AutoZoom", true);
    }
}

std::unique_ptr<BaseSolver> Solver::Create(const std::string& name, const MapInterface& map) {
    if (name == "ESX") {
        return std::make_unique<ESXSolver>(map);
    }
    if (name == "OnePass") {
        return std::make_unique<OnePassSolver>(map);
    }
    if (name == "MultiPass") {
        return std::make_unique<MultiPassSolver>(map);
    }
    if (name == "OnePassPlus") {
        return std::make_unique<OnePassPlusSolver>(map);
    }
    if (name == "SVPPlus") {
        return std::make_unique<SVPPlusSolver>(map);
    }
    throw std::invalid_argument("未知求解器 " + name);
}

void Solver::runSolver() {
    LOG(INFO) << query_.getInfoInStr(*map_);
    const auto result = solve();
    for (const auto& path : result) {
        LOG(INFO) << path.getInfoOfPath(*map_);
    }
    if (plot_options_.enabled) {
        SolutionPlotter::Write(*map_, query_, result, getSolverType(), plot_options_);
    }
}
}
