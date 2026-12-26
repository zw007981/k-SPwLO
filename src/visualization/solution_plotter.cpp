#include "solution_plotter.h"

#include <easylogging++.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

#include "route_map.h"

namespace k_spwlo {
namespace {
using visualization::Box;
using visualization::drawEndpoint;
using visualization::routeColor;
using visualization::RouteMap;
using visualization::SvgWriter;

constexpr std::string_view INK = "#172b44";
constexpr std::string_view MUTED = "#586d84";
constexpr std::string_view BORDER = "#dce4ed";
constexpr double MARGIN = 48;
constexpr double MAP_WIDTH = 1060;
constexpr double PANEL_X = MARGIN + MAP_WIDTH + 44;

// 由实际算法类型生成标题和安全的文件名前缀。
std::string solverName(SolverType type) {
    switch (type) {
        case SolverType::ONE_PASS:
            return "OnePass";
        case SolverType::MULTI_PASS:
            return "MultiPass";
        case SolverType::ONE_PASS_PLUS:
            return "OnePassPlus";
        case SolverType::SVP_PLUS:
            return "SVPPlus";
        case SolverType::ESX:
            return "ESX";
        default:
            throw std::invalid_argument("无法绘制未知求解器");
    }
}

// 输出可还原的最短浮点表示，避免相邻阈值覆盖同一文件。
std::string threshold(double value) {
    std::array<char, 32> buffer{};
    const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
    if (result.ec != std::errc{}) {
        throw std::runtime_error("无法格式化阈值");
    }
    return std::string(buffer.data(), result.ptr);
}

// 普通数值保留两位小数，极大或极小的值改用科学计数。
std::string number(long double value) {
    std::ostringstream text;
    text.imbue(std::locale::classic());
    if (std::abs(value) >= 1e6L || (value != 0 && std::abs(value) < 0.005L)) {
        text << std::scientific;
    } else {
        text << std::fixed;
    }
    text << std::setprecision(2) << value;
    return text.str();
}

// 以 P0 的总权重为基准，返回指定路径的权重差。
std::string weightIncrease(const Solution& paths, size_t index) {
    if (index == 0) {
        return "最短路径";
    }
    const long double base = paths.front().getCost();
    const auto difference = paths[index].getCost() - base;
    return (difference >= 0 ? "+" : "") + number(difference);
}

// 统一图头，保留文件脱离日志后复现查询所需的参数。
void header(SvgWriter& svg, const std::string& name, const Query& query, double width) {
    svg.path("M50 78 H68 L92 48 H110", "#2563eb", 6);
    svg.path("M50 48 H68 L92 78 H110", "#883acc", 6);
    svg.circle({50, 78}, 6, "#2563eb");
    svg.circle({110, 78}, 6, "#883acc");
    svg.text({132, 76}, "k-SPwLO", 37, INK, 700);
    svg.rect({345, 40, 2, 45}, BORDER);
    svg.text({378, 76}, name, 34, INK, 700);
    const auto endpoints =
        std::to_string(query.src_node) + "  →  " + std::to_string(query.tgt_node);
    const auto limit = "K = " + std::to_string(query.k);
    const auto ratio = "θ = " + threshold(query.theta);
    const double limit_right = width - MARGIN - ratio.size() * 13 - 50;
    const double separator = limit_right - limit.size() * 14 - 30;
    svg.text({separator - 42, 71}, endpoints, 23, INK, 600, "end");
    svg.rect({separator, 47, 1, 31}, BORDER);
    svg.text({limit_right, 71}, limit, 21, MUTED, 600, "end");
    svg.text({width - MARGIN, 71}, ratio, 21, MUTED, 600, "end");
    svg.rect({MARGIN, 114, width - 2 * MARGIN, 1}, BORDER);
}

// 按实际发现顺序展示路径，不根据代价重新排序。
void summary(SvgWriter& svg, const Query& query, const Solution& paths, double right) {
    svg.text({PANEL_X, 178}, "路径代价", 28, INK, 700);
    const auto count = std::to_string(paths.size()) + " / " + std::to_string(query.k);
    svg.text({right, 178}, count, 24, "#0c7664", 700, "end");
    if (paths.empty()) {
        svg.text({PANEL_X, 246}, "起终点之间没有可通行路径", 21, MUTED);
        return;
    }
    // 矩阵随路径数变宽时，代价表的两列数值也随之分开。
    const double weight_right = PANEL_X + (right - PANEL_X) * 0.58;
    svg.text({PANEL_X, 233}, "路径", 17, MUTED);
    svg.text({weight_right, 233}, "总权重", 17, MUTED, 400, "end");
    svg.text({right, 233}, "较 P0 增加的权重", 17, MUTED, 400, "end");
    for (size_t index = 0; index < paths.size(); ++index) {
        const double y = 277 + 60 * index;
        svg.rect({PANEL_X, y - 28, right - PANEL_X, 1}, BORDER);
        svg.rect({PANEL_X, y - 4, 40, 8}, routeColor(index), 4);
        svg.text({PANEL_X + 54, y + 7}, "P" + std::to_string(index), 21, routeColor(index), 700);
        svg.text({weight_right, y + 7}, number(paths[index].getCost()), 20, INK, 600, "end");
        svg.text({right, y + 7}, weightIncrease(paths, index), 19, MUTED, 400, "end");
    }
}

// 上三角中行是先选路径，列是后选路径。颜色按原始阈值判定。
void matrix(SvgWriter& svg, const Solution& paths, double theta, double top, double right) {
    const double left = PANEL_X + 56;
    const double cell = (right - left) / paths.size();
    const double first_row = top + 86;
    svg.beginGroup("overlap-matrix");
    svg.text({PANEL_X, top}, "相似度", 26, INK, 700);
    for (size_t row = 0; row < paths.size(); ++row) {
        const auto name = "P" + std::to_string(row);
        const double y = first_row + row * 59;
        const double length = paths[row].getCost();
        svg.text({PANEL_X, y + 7}, name, 19, routeColor(row), 700);
        svg.text({left + cell * (row + 0.5), top + 46}, name, 19, routeColor(row), 700, "middle");
        for (size_t column = 0; column < paths.size(); ++column) {
            const double x = left + column * cell;
            if (column <= row) {
                svg.rect({x + 3, y - 25, cell - 6, 50}, "#f2f5f9", 7);
                svg.text({x + cell / 2, y + 6}, "–", 18, "#98a8bd", 400, "middle");
                continue;
            }
            // 按候选路径的行进顺序累加，分母仍为先选路径总权重。
            const double shared = paths[column].sharedWeight(paths[row]);
            const bool passed = BaseSolver::WithinLimit(shared, length, theta);
            const auto ratio = static_cast<long double>(shared) / length;
            const bool near = ratio >= 0.8L * theta;
            const auto fill = !passed ? "#ffe1e6" : near ? "#ffebc7" : "#d9f4e9";
            const auto ink = !passed ? "#ad2036" : near ? "#915400" : "#09664e";
            svg.rect({x + 3, y - 25, cell - 6, 50}, fill, 7);
            const auto value = number(ratio * 100) + "%";
            svg.text({x + cell / 2, y + 6}, value, value.size() > 7 ? 14 : 18, ink, 700, "middle");
        }
    }
    const double y = first_row + 9 + 59 * paths.size();
    svg.circle({PANEL_X + 6, y}, 6, "#219775");
    svg.text({PANEL_X + 20, y + 6}, "合格", 16, MUTED);
    svg.circle({PANEL_X + 113, y}, 6, "#e19b26");
    svg.text({PANEL_X + 127, y + 6}, "接近阈值", 16, MUTED);
    svg.circle({PANEL_X + 270, y}, 6, "#dc354c");
    svg.text({PANEL_X + 284, y + 6}, "达到或超限", 16, MUTED);
    svg.endGroup();
}

// 总览在侧栏为每条结果和每个矩阵格保留可读的最小尺寸。
void overview(SvgWriter& svg, RouteMap& map, const Query& query, const Solution& paths,
              const PlotOptions& options, double width, double height) {
    map.draw({MARGIN, 148});
    summary(svg, query, paths, width - MARGIN);
    if (options.show_overlap_matrix && paths.size() > 1) {
        matrix(svg, paths, query.theta, 334 + 60 * paths.size(), width - MARGIN);
    }
    const double y = height - 53;
    drawEndpoint(svg, {65, y}, true, 10);
    svg.text({86, y + 7}, "起点", 19, MUTED);
    drawEndpoint(svg, {196, y}, false, 10);
    svg.text({218, y + 7}, "终点", 19, MUTED);
    svg.rect({307, y - 1.5, 39, 3}, "#a8b6c7", 1.5);
    svg.text({359, y + 7}, "路网", 19, MUTED);
    svg.text({MARGIN + MAP_WIDTH, y + 7}, "共享路段错开显示", 18, MUTED, 400, "end");
}

// 各个子图共用底图和比例，当前路径突出显示。
void details(SvgWriter& svg, RouteMap& map, const Solution& paths, Box area, size_t columns) {
    for (size_t index = 0; index < paths.size(); ++index) {
        const double x = MARGIN + (index % columns) * (area.width + 28);
        const double y = 154 + (index / columns) * 566;
        const auto color = routeColor(index);
        svg.beginGroup("detail-" + std::to_string(index));
        svg.rect({x, y, 8, 36}, color, 4);
        svg.text({x + 22, y + 28}, "P" + std::to_string(index), 30, color, 700);
        svg.text({x + 98, y + 26}, "总权重  " + number(paths[index].getCost()), 21, INK, 600);
        const auto increase = weightIncrease(paths, index);
        svg.text({x + area.width, y + 26}, index == 0 ? increase : "较 P0 " + increase, 20, MUTED,
                 400, "end");
        map.draw({x, y + 60}, index);
        svg.text({x, y + 60 + area.height + 36},
                 std::to_string(paths[index].size() - 1) + " 条有向边", 18, MUTED);
        svg.endGroup();
    }
}
}

std::vector<std::filesystem::path> SolutionPlotter::Write(const MapInterface& map,
                                                          const Query& query, const Solution& paths,
                                                          SolverType type,
                                                          const PlotOptions& options) {
    if (!options.enabled) {
        return {};
    }
    // 公开画图入口也接受外部结果，写文件前先排除错配和零分母。
    if (!map.isNodeAvailable(query.src_node) || !map.isNodeAvailable(query.tgt_node) ||
        query.k < 1 || !(query.theta > 0 && query.theta <= 1) ||
        paths.size() > static_cast<size_t>(query.k)) {
        throw std::invalid_argument("无效绘图查询");
    }
    for (const auto& path : paths) {
        if (path.empty() || path.nodes_.front() != query.src_node ||
            path.back() != query.tgt_node || (path.getCost() == 0 && paths.size() > 1)) {
            throw std::invalid_argument("路径与绘图查询不匹配");
        }
    }
    const auto directory = std::filesystem::absolute(options.directory).lexically_normal();
    std::filesystem::create_directories(directory);
    LOG(INFO) << "Saving SVG files in " << directory.string();
    const auto name = solverName(type);
    const auto stem = name + "_" + std::to_string(query.src_node) + "_" +
                      std::to_string(query.tgt_node) + "_k" + std::to_string(query.k) + "_theta" +
                      threshold(query.theta);
    std::vector<std::filesystem::path> files;
    files.reserve(2);
    files.emplace_back(directory / (stem + ".svg"));
    const bool has_matrix = options.show_overlap_matrix && paths.size() > 1;
    const auto width =
        std::max(1600.0, PANEL_X + MARGIN + 56 + (has_matrix ? 108.0 * paths.size() : 0));
    const auto height =
        std::max(1000.0, has_matrix ? 590 + 119.0 * paths.size() : 400 + 60.0 * paths.size());
    // 打开文件前区分新建和覆盖，关闭成功后再逐图报告。
    const bool replace_overview = std::filesystem::exists(files.front());
    SvgWriter main(files.front(), width, height, name + " · 路径总览");
    main.rect({0, 0, width, height}, "white");
    header(main, name, query, width);
    RouteMap overview_map(main, map, query, paths, options, {0, 0, MAP_WIDTH, height - 245});
    overview(main, overview_map, query, paths, options, width, height);
    main.finish();
    LOG(INFO) << (replace_overview ? "Overwrote" : "Created") << " path overview at "
              << files.front().string();
    if (options.show_individual_paths && !paths.empty()) {
        files.emplace_back(directory / (stem + "_details.svg"));
        const size_t columns = std::min<size_t>(paths.size(), 3);
        const auto rows = (paths.size() + columns - 1) / columns;
        const double detail_height = 190 + 566.0 * rows;
        const Box area{0, 0, (1600 - 2 * MARGIN - 28 * (columns - 1)) / columns, 410};
        const bool replace_details = std::filesystem::exists(files.back());
        SvgWriter panels(files.back(), 1600, detail_height, name + " · 逐条路径对照");
        panels.rect({0, 0, 1600, detail_height}, "white");
        header(panels, name, query, 1600);
        RouteMap detail_map(panels, map, query, paths, options, area);
        details(panels, detail_map, paths, area, columns);
        panels.text({MARGIN, detail_height - 34}, "灰色虚线为先前路径，深色描边为同向共享路段", 18,
                    MUTED);
        panels.finish();
        LOG(INFO) << (replace_details ? "Overwrote" : "Created") << " path comparison at "
                  << files.back().string();
    }
    return files;
}
}
