#pragma once

#include <boost/functional/hash.hpp>
#include <optional>
#include <unordered_map>

#include "solution_plotter.h"
#include "svg_writer.h"

namespace k_spwlo::visualization {
// 返回同一编号在总览、对照和图例中共用的颜色。
std::string_view routeColor(size_t index);
// 绘制端点符号，起点用圆形，终点用星形。
void drawEndpoint(SvgWriter& svg, Point center, bool start, double radius);

// 只对屏幕坐标进行分道，不改动求解结果。
class RouteMap {
public:
    // 按视野大小投影并定义可复用的静态路网。
    RouteMap(SvgWriter& svg, const MapInterface& map, const Query& query, const Solution& paths,
             const PlotOptions& options, Box area);
    // 在给定位置绘制总览，指定编号时仅突出这一条路径。
    void draw(Point origin, std::optional<size_t> focus = std::nullopt);

protected:
    // 按路径相对于起终点连线的位置确定道路上的显示顺序。
    void prepareLanes();
    // 以可通行节点或结果范围为边界，等比缩放并翻转纵轴。
    void project(const MapInterface& map);
    // 绘制底图，每对双向道路只画一次。
    void network(const MapInterface& map) const;
    // 按统一的道路方向计算偏移，反向行驶也分配独立位置。
    Point offset(EdgeID edge, size_t index) const;
    // 绘制指定路径的线段与箭头，单图中突出已使用的有向边。
    void route(size_t index, bool detail) const;
    // 选最长连续独占路段的中间位置放置编号。
    void labelRoute(size_t index) const;
    // 起终点最上层显示，避免被路径覆盖。
    void endpoints() const;

protected:
    // 当前文件的图元输出器。
    SvgWriter& svg_;
    // 起终点编号。
    const Query& query_;
    // 按实际发现顺序排列的结果。
    const Solution& paths_;
    // 本次输出的绘图选项。
    const PlotOptions& options_;
    // 子图的宽高，所有对照视图使用相同比例。
    Box area_;
    // 保留原始节点编号，所有画面查询复用投影。
    std::vector<Point> points_;
    // 用无向端点索引全部使用者，按路径所在侧排列。
    std::unordered_map<EdgeID, std::vector<size_t>, boost::hash<EdgeID>> lanes_;
};
}
