#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <json.hpp>

#include "../src/map/edge_filter.h"
#include "../src/map/map.h"
#include "../src/solver/solver.h"
#include "../src/visualization/svg_writer.h"
#include "temporary_config.hpp"

namespace k_spwlo::test_graph {
namespace {
// 只读检查目录，避免测试覆盖用户的示例图。
class PlotSolverProbe : public Solver {
public:
    // 复用实际配置解析流程。
    using Solver::Solver;
    // 读取解析后的绘图目录，不触发求解。
    std::filesystem::path outputDirectory() const { return plot_options_.directory; }
};

// 为每个测试创建独占输出目录，析构时清理生成的图。
class PlotFixture : public testing::Test {
protected:
    // 读取文件全文，检查独立 SVG 的内容。
    static std::string Read(const std::filesystem::path& file) {
        std::ifstream input(file);
        return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    }
    // 固定参考查询，避免用户调整示例参数后读错测试文件。
    void SetUp() override {
        config_ = {{"Solver", "MultiPass"}, {"SrcID", 0}, {"DstID", 66}, {"K", 3}, {"Theta", 0.5}};
        config_["MapFilePath"] = KSP_DATA_DIR "/map_example.txt";
        config_["Visualization"] = {{"Enable", true}, {"OutputDirectory", output_.string()}};
    }
    // 只清理本例临时目录内的测试产物。
    void TearDown() override {
        std::filesystem::remove_all(output_);
        std::filesystem::remove(map_file_);
    }
    // 保存配置，执行完整命令行调用链。
    void runQuery() const {
        std::ofstream(temporary_.path()) << config_;
        Solver(temporary_.path().string()).runSolver();
    }
    // 捕获一次成功运行的终端日志，检查实际文件与提示一致。
    std::string runAndReadLog() const {
        testing::internal::CaptureStdout();
        EXPECT_NO_THROW(runQuery());
        return testing::internal::GetCapturedStdout();
    }
    // 独占目录，避免并发测试干扰。
    TemporaryConfig temporary_;
    // 输出路径。
    const std::filesystem::path output_ = temporary_.path().parent_path() / "svg";
    // 退化场景使用的地图。
    const std::filesystem::path map_file_ = temporary_.path().parent_path() / "graph.map";
    // 允许各测试修改输入配置。
    nlohmann::json config_;
};

// 启动目录和配置所在目录都不应改变相对输出位置。
TEST_F(PlotFixture, ProjectOutputDirectory) {
    const auto root = std::filesystem::path(KSP_DATA_DIR).parent_path();
    EXPECT_EQ(PlotSolverProbe().outputDirectory(), root / "output");
    auto& options = config_["Visualization"];
    options.erase("OutputDirectory");
    std::ofstream(temporary_.path()) << config_;
    EXPECT_EQ(PlotSolverProbe(temporary_.path().string()).outputDirectory(), root / "output");
    options["OutputDirectory"] = "./output/plots";
    std::ofstream(temporary_.path()) << config_;
    EXPECT_EQ(PlotSolverProbe(temporary_.path().string()).outputDirectory(), root / "output/plots");
}

// 旧图与新图可同时出现，逐个核对绝对路径和覆盖结果。
TEST_F(PlotFixture, ReportCreatedAndOverwrittenFiles) {
    const auto overview = output_ / "MultiPass_0_66_k3_theta0.5.svg";
    const auto details = output_ / "MultiPass_0_66_k3_theta0.5_details.svg";
    config_["Visualization"]["ShowIndividualPaths"] = false;
    const auto first = runAndReadLog();
    EXPECT_NE(first.find("Saving SVG files in " + output_.string()), std::string::npos);
    EXPECT_NE(first.find("Created path overview at " + overview.string()), std::string::npos);
    EXPECT_EQ(first.find(details.string()), std::string::npos);
    const auto original = Read(overview);
    ASSERT_FALSE(original.empty());
    // 留下比新图更长的旧文件，确保没有追加或残留尾部。
    std::ofstream(overview, std::ios::app) << "stale data";
    config_["Visualization"]["ShowIndividualPaths"] = true;
    const auto second = runAndReadLog();
    EXPECT_NE(second.find("Overwrote path overview at " + overview.string()), std::string::npos);
    EXPECT_NE(second.find("Created path comparison at " + details.string()), std::string::npos);
    EXPECT_EQ(Read(overview), original);
    const auto comparison = Read(details);
    ASSERT_FALSE(comparison.empty());
    std::ofstream(details) << "old comparison";
    const auto third = runAndReadLog();
    EXPECT_NE(third.find("Overwrote path comparison at " + details.string()), std::string::npos);
    EXPECT_EQ(Read(details), comparison);
}

// 对照图无法写入时仍报告总览成功，不能误报对照图已生成。
TEST_F(PlotFixture, ReportOnlyFinishedFiles) {
    const auto overview = output_ / "MultiPass_0_66_k3_theta0.5.svg";
    const auto details = output_ / "MultiPass_0_66_k3_theta0.5_details.svg";
    std::filesystem::create_directories(details);
    testing::internal::CaptureStdout();
    EXPECT_THROW(runQuery(), std::ios_base::failure);
    const auto log = testing::internal::GetCapturedStdout();
    EXPECT_NE(log.find("Created path overview at " + overview.string()), std::string::npos);
    EXPECT_EQ(log.find("path comparison at "), std::string::npos);
    EXPECT_TRUE(std::filesystem::is_directory(details));
}

// 总览与逐条对照都按总权重差显示，等长路径的增加值为零。
TEST_F(PlotFixture, OverviewAndDetails) {
    std::ofstream(temporary_.path()) << config_;
    Solver solver(temporary_.path().string());
    EXPECT_EQ(solver.solve().size(), 3U);
    EXPECT_FALSE(std::filesystem::exists(output_));
    solver.runSolver();
    const auto overview = Read(output_ / "MultiPass_0_66_k3_theta0.5.svg");
    const auto details = Read(output_ / "MultiPass_0_66_k3_theta0.5_details.svg");
    for (const auto& svg : {overview, details}) {
        EXPECT_NE(svg.find("http://www.w3.org/2000/svg"), std::string::npos);
        EXPECT_NE(svg.find("</svg>"), std::string::npos);
        EXPECT_NE(svg.find("MultiPass"), std::string::npos);
        EXPECT_EQ(svg.find("+18.18%"), std::string::npos);
        EXPECT_NE(svg.find("P2"), std::string::npos);
        EXPECT_NE(svg.find("class=\"direction\""), std::string::npos);
        EXPECT_EQ(svg.find("class=\"node-id\""), std::string::npos);
    }
    EXPECT_NE(overview.find("class=\"route-label\""), std::string::npos);
    EXPECT_NE(overview.find(">共享路段错开显示</text>"), std::string::npos);
    EXPECT_NE(overview.find(">较 P0 增加的权重</text>"), std::string::npos);
    EXPECT_NE(overview.find(">+0.00</text>"), std::string::npos);
    EXPECT_NE(overview.find(">+2.00</text>"), std::string::npos);
    EXPECT_EQ(overview.find("绕行增幅"), std::string::npos);
    EXPECT_NE(details.find("id=\"detail-2\""), std::string::npos);
    EXPECT_NE(details.find(">较 P0 +2.00</text>"), std::string::npos);
}

// 共享权重为 2、5 和 4，按先选路径的权重 11 计算相似度。
TEST_F(PlotFixture, UpperTriangleSimilarity) {
    runQuery();
    const auto svg = Read(output_ / "MultiPass_0_66_k3_theta0.5.svg");
    const auto start = svg.find("id=\"overlap-matrix\"");
    ASSERT_NE(start, std::string::npos);
    EXPECT_NE(svg.find(">相似度</text>", start), std::string::npos);
    EXPECT_EQ(svg.find("有向边重叠率"), std::string::npos);
    EXPECT_EQ(svg.find("行与列共享"), std::string::npos);
    // 按行检查所有单元格，防止只换标题或错误对调分母。
    auto cursor = start;
    for (const auto& value : {"–", "18.18%", "45.45%", "–", "–", "36.36%", "–", "–", "–"}) {
        cursor = svg.find("<rect ", cursor);
        ASSERT_NE(cursor, std::string::npos);
        const auto begin = svg.find("<text ", cursor);
        ASSERT_NE(begin, std::string::npos);
        cursor = svg.find("</text>", begin);
        ASSERT_NE(cursor, std::string::npos);
        const auto text = svg.rfind('>', cursor);
        ASSERT_NE(text, std::string::npos);
        EXPECT_EQ(svg.substr(text + 1, cursor - text - 1), value);
    }
}

// 关闭或省略可视化时不应创建输出目录。
TEST_F(PlotFixture, Disabled) {
    config_["Visualization"]["Enable"] = false;
    runQuery();
    EXPECT_FALSE(std::filesystem::exists(output_));
    config_.erase("Visualization");
    runQuery();
    EXPECT_FALSE(std::filesystem::exists(output_));
}

// 单图模式下可以显示编号并隐藏箭头及重叠矩阵。
TEST_F(PlotFixture, Options) {
    config_["Solver"] = "ESX";
    auto& options = config_["Visualization"];
    options["ShowNodeID"] = true;
    options["ShowDirection"] = false;
    options["ShowOverlapMatrix"] = false;
    options["ShowIndividualPaths"] = false;
    options["AutoZoom"] = false;
    runQuery();
    const auto svg = Read(output_ / "ESX_0_66_k3_theta0.5.svg");
    EXPECT_NE(svg.find("class=\"node-id\""), std::string::npos);
    EXPECT_EQ(svg.find("class=\"direction\""), std::string::npos);
    EXPECT_EQ(svg.find("overlap-matrix"), std::string::npos);
    EXPECT_FALSE(std::filesystem::exists(output_ / "ESX_0_66_k3_theta0.5_details.svg"));
}

// 竖线、不可达和同点查询都能生成有限坐标，且不除以零。
TEST_F(PlotFixture, DegenerateBounds) {
    std::ofstream(map_file_) << "-1,0:-1,5\n-1,5:\n";
    config_["MapFilePath"] = map_file_.string();
    for (auto [source, target] : std::vector<EdgeID>{{0, 1}, {1, 0}, {1, 1}}) {
        config_["SrcID"] = source;
        config_["DstID"] = target;
        runQuery();
        const auto file = "MultiPass_" + std::to_string(source) + "_" + std::to_string(target) +
                          "_k3_theta0.5.svg";
        const auto svg = Read(output_ / file);
        ASSERT_FALSE(svg.empty());
        EXPECT_EQ(svg.find("nan"), std::string::npos);
        EXPECT_EQ(svg.find("inf"), std::string::npos);
        EXPECT_EQ(svg.find("overlap-matrix"), std::string::npos);
        EXPECT_NE(svg.find(source > target ? "0 / 3" : "1 / 3"), std::string::npos);
    }
}

// 输出目标被普通文件占用时不能静默报告成功。
TEST_F(PlotFixture, UnwritableDirectory) {
    std::ofstream(output_) << "keep";
    EXPECT_THROW(runQuery(), std::filesystem::filesystem_error);
    EXPECT_EQ(Read(output_), "keep");
}

// 共享一条几何道路但反向行驶，屏幕分道且统计无共享。
TEST_F(PlotFixture, OppositeDirections) {
    std::ofstream(map_file_) << "0,0:1,0;1,2\n1,0:1,2;2,2\n1,2:1,0;2,2\n2,2:\n";
    Map graph;
    graph.loadMapFromFile(map_file_.string());
    EdgeFilter view(graph);
    EXPECT_EQ(view.getNodePosition(2).y(), 2);
    EXPECT_THROW(view.getNodePosition(-1), std::out_of_range);
    const Solution paths{Path({0, 1, 2, 3}, graph), Path({0, 2, 1, 3}, graph)};
    PlotOptions options;
    options.enabled = true;
    options.directory = output_;
    const auto files =
        SolutionPlotter::Write(view, Query(0, 3, 2, 0.5), paths, SolverType::ONE_PASS, options);
    ASSERT_EQ(files.size(), 2U);
    const auto overview = Read(files.front());
    EXPECT_NE(overview.find(">0.00%</text>"), std::string::npos);
    EXPECT_NE(overview.find("L524.50 "), std::string::npos);
    EXPECT_NE(overview.find("L535.50 "), std::string::npos);
    EXPECT_EQ(Read(files.back()).find("class=\"shared\""), std::string::npos);
}

// 两个相邻阈值都显示为百分之五十，颜色必须跟随严格判据。
TEST_F(PlotFixture, ThresholdColor) {
    std::ofstream(map_file_) << "0,0:1,0\n1,0:2,0;1,1\n1,1:2,0\n2,0:\n";
    Map graph;
    graph.loadMapFromFile(map_file_.string());
    const Solution paths{Path({0, 1, 3}, graph), Path({0, 1, 2, 3}, graph)};
    PlotOptions options;
    options.enabled = true;
    options.directory = output_;
    options.show_individual_paths = false;
    const auto render = [&](double theta) {
        return SolutionPlotter::Write(graph, Query(0, 3, 2, theta), paths, SolverType::MULTI_PASS,
                                      options)
            .front();
    };
    const auto equal = render(0.5);
    const auto above = render(std::nextafter(0.5, 1.0));
    EXPECT_NE(equal, above);
    EXPECT_NE(Read(equal).find("#ffe1e6"), std::string::npos);
    EXPECT_EQ(Read(above).find("#ffe1e6"), std::string::npos);
    EXPECT_NE(Read(above).find("#ffebc7"), std::string::npos);
}

// SVG 文本按 XML 规则转义，避免把内容误认为标签。
TEST_F(PlotFixture, EscapeText) {
    visualization::SvgWriter writer(map_file_, 120, 100, "A & B");
    writer.text({1, 30}, "<path>", 12, "black");
    writer.finish();
    const auto svg = Read(map_file_);
    EXPECT_NE(svg.find("A &amp; B"), std::string::npos);
    EXPECT_NE(svg.find("&lt;path&gt;"), std::string::npos);
}

// 关闭绘图时不应要求其他绘图参数或可用输出目录。
TEST_F(PlotFixture, IgnoreDisabledSettings) {
    config_["Visualization"]["Enable"] = false;
    config_["Visualization"]["OutputDirectory"] = nullptr;
    EXPECT_NO_THROW(runQuery());
    EXPECT_FALSE(std::filesystem::exists(output_));
}

// 拒绝与查询端点不匹配的结果，避免用错坐标或绘制半张图。
TEST_F(PlotFixture, MismatchedPath) {
    Map graph;
    graph.loadMapFromFile(KSP_DATA_DIR "/map_example.txt");
    PlotOptions options;
    options.enabled = true;
    options.directory = output_;
    const Solution paths{Path({0, 1}, graph)};
    EXPECT_THROW(
        SolutionPlotter::Write(graph, Query(0, 66, 1, 0.5), paths, SolverType::MULTI_PASS, options),
        std::invalid_argument);
    EXPECT_FALSE(std::filesystem::exists(output_));
}

// 六条路径的对照图需要换行，所有卡片仍共用同一份路网。
TEST_F(PlotFixture, MultipleRows) {
    std::ofstream(map_file_) << "0,0:1,0;1,1;1,2;1,3;1,4;1,5\n"
                             << "1,0:2,0\n1,1:2,0\n1,2:2,0\n1,3:2,0\n1,4:2,0\n1,5:2,0\n2,0:\n";
    config_["MapFilePath"] = map_file_.string();
    config_["DstID"] = 7;
    config_["K"] = 6;
    runQuery();
    const auto details = Read(output_ / "MultiPass_0_7_k6_theta0.5_details.svg");
    EXPECT_NE(details.find("id=\"detail-5\""), std::string::npos);
    EXPECT_NE(details.find("id=\"network\""), std::string::npos);
    EXPECT_EQ(details.find("id=\"network\""), details.rfind("id=\"network\""));
}
}
}
