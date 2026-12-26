#pragma once

#include <filesystem>
#include <vector>

#include "../solver/base_solver.h"

namespace k_spwlo {
// 缺省配置不写文件，示例配置显式开启。
struct PlotOptions {
    // 导出总开关。
    bool enabled = false;
    // 命令行传入解析后的绝对路径，直接调用时可指定目录。
    std::filesystem::path directory{"output"};
    // 显示普通节点编号，起终点始终标记。
    bool show_node_id = false;
    // 在足够长的路径段上显示方向。
    bool show_direction = true;
    // 在总览侧栏显示路径相似度的上三角矩阵。
    bool show_overlap_matrix = true;
    // 在单独的文件中逐条对照路径。
    bool show_individual_paths = true;
    // 以结果的联合范围取景，无结果时显示全图。
    bool auto_zoom = true;
};

// 输出层只消费本次结果，不触发搜索或修改地图。
class SolutionPlotter {
public:
    // 按算法和查询命名，逐图报告写入结果并返回绝对路径。
    static std::vector<std::filesystem::path> Write(const MapInterface& map, const Query& query,
                                                    const Solution& paths, SolverType type,
                                                    const PlotOptions& options);
};
}
