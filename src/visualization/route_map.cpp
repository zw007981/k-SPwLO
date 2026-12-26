#include "route_map.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace k_spwlo::visualization {
namespace {
// 屏幕向量加法。
Point operator+(Point left, Point right) { return {left.x + right.x, left.y + right.y}; }

// 屏幕向量减法。
Point operator-(Point left, Point right) { return {left.x - right.x, left.y - right.y}; }

// 沿指定向量移动若干像素。
Point operator*(Point value, double factor) { return {value.x * factor, value.y * factor}; }

// 返回屏幕坐标下的单位切向量，重合点不施加偏移。
Point tangent(Point delta) {
    const double length = std::hypot(delta.x, delta.y);
    return length > 0 ? Point{delta.x / length, delta.y / length} : Point{0, 0};
}

// 以固定端点顺序合并正反向道路。
EdgeID road(EdgeID edge) { return std::minmax(edge.first, edge.second); }

// 序列化路径命令使用独立于进程语言环境的小数点。
std::ostringstream commands() {
    std::ostringstream data;
    data.imbue(std::locale::classic());
    data << std::fixed << std::setprecision(2);
    return data;
}

// 每对坐标之间保留一个空格，支持连续的曲线控制点。
std::ostream& operator<<(std::ostream& stream, Point point) {
    return stream << point.x << ' ' << point.y << ' ';
}

// 箭头沿当前线段切线放置，不影响路口。
void chevron(std::ostream& data, Point center, Point direction, double size) {
    const Point normal{-direction.y, direction.x};
    const auto back = center - direction * (size * 0.6);
    data << 'M' << back + normal * size << 'L' << center + direction * (size * 0.7) << 'L'
         << back - normal * size;
}
}

std::string_view routeColor(size_t index) {
    constexpr std::array<std::string_view, 10> COLORS{"#2563eb", "#e96a18", "#883acc", "#02869d",
                                                      "#ae8105", "#d42b77", "#157c65", "#5145b9",
                                                      "#995337", "#427398"};
    return COLORS[index % COLORS.size()];
}

void drawEndpoint(SvgWriter& svg, Point center, bool start, double radius) {
    if (start) {
        svg.circle(center, radius, "#07835f", "white", radius * 0.23);
        svg.circle(center, radius * 0.36, "white");
        return;
    }
    auto star = commands();
    constexpr double PI = 3.141592653589793;
    for (int index = 0; index < 10; ++index) {
        const auto angle = PI * (index / 5.0 - 0.5);
        const auto distance = radius * (index % 2 == 0 ? 1.55 : 0.76);
        star << (index == 0 ? 'M' : 'L')
             << center + Point{std::cos(angle), std::sin(angle)} * distance;
    }
    star << 'Z';
    svg.path(star.str(), "white", radius * 0.2, "#dc354c");
}

RouteMap::RouteMap(SvgWriter& svg, const MapInterface& map, const Query& query,
                   const Solution& paths, const PlotOptions& options, Box area)
    : svg_(svg),
      query_(query),
      paths_(paths),
      options_(options),
      area_(area),
      points_(map.getNumNodes()) {
    project(map);
    network(map);
}

void RouteMap::prepareLanes() {
    // 沿起终点连线的法向排列路径，减少汇入时交叉。
    const auto axis = tangent(points_.at(query_.tgt_node) - points_.at(query_.src_node));
    std::vector<double> side(paths_.size(), 0);
    for (size_t index = 0; index < paths_.size(); ++index) {
        for (auto id : paths_[index].nodes_) {
            const auto point = points_.at(id);
            side[index] += point.y * axis.x - point.x * axis.y;
        }
        side[index] /= paths_[index].size();
        for (const auto& [edge, weight] : paths_[index].edge_to_wgt_) {
            auto& group = lanes_[road(edge)];
            if (group.empty()) {
                group.reserve(std::min<size_t>(paths_.size(), 4));
            }
            group.emplace_back(index);
        }
    }
    for (auto& [edge, lanes] : lanes_) {
        std::stable_sort(lanes.begin(), lanes.end(),
                         [&](size_t left, size_t right) { return side[left] < side[right]; });
    }
}

void RouteMap::project(const MapInterface& map) {
    // 长双精度保留极端坐标相减时的范围。
    const auto origin = map.getNodePosition(query_.src_node);
    auto low = origin;
    auto high = origin;
    const auto include = [&](NodeID id) {
        const auto node = map.getNodePosition(id);
        low.x_ = std::min(low.x(), node.x());
        low.y_ = std::min(low.y(), node.y());
        high.x_ = std::max(high.x(), node.x());
        high.y_ = std::max(high.y(), node.y());
    };
    if (options_.auto_zoom && !paths_.empty() && query_.src_node != query_.tgt_node) {
        for (const auto& path : paths_) {
            for (const auto id : path.nodes_) {
                include(id);
            }
        }
    } else {
        for (size_t id = 0; id < points_.size(); ++id) {
            if (map.isNodeAvailable(id)) {
                include(id);
            }
        }
    }
    // 先计算单位像素对应的地图范围，水平线、竖线和单点均可用。
    const double margin = area_.width > 700 ? 84 : 48;
    const long double span_x = static_cast<long double>(high.x()) - low.x();
    const long double span_y = static_cast<long double>(high.y()) - low.y();
    auto unit = std::max(span_x / (area_.width - 2 * margin), span_y / (area_.height - 2 * margin));
    if (unit == 0) {
        unit = 1;
    }
    // 远离局部视野的坐标限制在画布外，避免输出无穷大。
    const auto pixels = [unit](long double value) {
        return static_cast<double>(std::clamp(value / unit, -1e7L, 1e7L));
    };
    for (size_t id = 0; id < points_.size(); ++id) {
        if (!map.isNodeAvailable(id)) {
            continue;
        }
        const auto node = map.getNodePosition(id);
        points_[id] = {
            area_.width / 2 + pixels(static_cast<long double>(node.x()) - low.x() - span_x / 2),
            area_.height / 2 - pixels(static_cast<long double>(node.y()) - low.y() - span_y / 2)};
    }
}

void RouteMap::network(const MapInterface& map) const {
    svg_.beginNetwork();
    auto roads = commands();
    const bool large = area_.width > 700;
    for (size_t id = 0; id < points_.size(); ++id) {
        if (!map.isNodeAvailable(id)) {
            continue;
        }
        const auto from = points_[id];
        for (auto target : map.getOutNodes(id)) {
            if (target < static_cast<NodeID>(id) && map.isEdgeAvailable(target, id)) {
                continue;
            }
            const auto to = points_.at(target);
            if (std::max(from.x, to.x) < 0 || std::min(from.x, to.x) > area_.width ||
                std::max(from.y, to.y) < 0 || std::min(from.y, to.y) > area_.height) {
                continue;
            }
            roads << 'M' << from << 'L' << to;
        }
    }
    svg_.path(roads.str(), "#cbd5e1", large ? 2.1 : 1.5);
    for (size_t id = 0; id < points_.size(); ++id) {
        const auto point = points_[id];
        if (map.isNodeAvailable(id) && point.x >= 0 && point.x <= area_.width && point.y >= 0 &&
            point.y <= area_.height) {
            svg_.circle(point, large ? 3.8 : 2.6, "#a5b4c6");
        }
    }
    svg_.endNetwork();
}

Point RouteMap::offset(EdgeID edge, size_t index) const {
    const auto key = road(edge);
    const auto& lanes = lanes_.at(key);
    if (lanes.size() == 1) {
        return {0, 0};
    }
    const auto delta = points_[key.second] - points_[key.first];
    const auto axis = points_[query_.tgt_node] - points_[query_.src_node];
    const auto direction = tangent(delta.x * axis.x + delta.y * axis.y < 0 ? delta * -1 : delta);
    const auto rank = std::find(lanes.begin(), lanes.end(), index) - lanes.begin();
    // 密集道路限制总偏移，避免分道跨越相邻路口。
    const double gap = std::min({11.0, 60.0 / lanes.size(), std::hypot(delta.x, delta.y) * 0.2});
    return Point{-direction.y, direction.x} * ((rank - (lanes.size() - 1) * 0.5) * gap);
}

void RouteMap::route(size_t index, bool detail) const {
    const auto& nodes = paths_[index].nodes_;
    const auto color = routeColor(index);
    const double width = detail ? 6 : 8;
    auto line = commands();
    auto arrows = commands();
    auto shared = commands();
    auto control = points_.at(nodes.front());
    line << 'M' << control;
    double since_arrow = 0;
    for (size_t step = 1; step < nodes.size(); ++step) {
        const EdgeID edge{nodes[step - 1], nodes[step]};
        const auto from = points_[edge.first];
        const auto to = points_[edge.second];
        const auto delta = to - from;
        const double length = std::hypot(delta.x, delta.y);
        const auto direction = tangent(delta);
        const auto shift = detail ? Point{0, 0} : offset(edge, index);
        const auto inset = direction * std::min(detail ? 7.0 : 17.0, length * 0.24);
        // 两个相邻偏移段用三次曲线相接，首尾始终落在真实端点。
        line << 'C' << control << from + shift << from + shift + inset << 'L' << to + shift - inset;
        control = to + shift;
        if (detail && std::any_of(paths_.begin(), paths_.begin() + index, [&](const Path& earlier) {
                return earlier.containsEdge(edge);
            })) {
            shared << 'M' << from << 'L' << to;
        }
        since_arrow += length;
        if (options_.show_direction && length > 30 && since_arrow > (detail ? 55 : 90)) {
            chevron(arrows, from + delta * 0.5 + shift, direction, width * 0.32);
            since_arrow = 0;
        }
    }
    line << 'Q' << control << points_.at(nodes.back());
    const auto data = line.str();
    svg_.path(data, "white", width + 3);
    if (shared.tellp() > 0) {
        svg_.path(shared.str(), "#24334b", width + 4, "none", false, "shared");
    }
    svg_.path(data, color, width, "none", false, "route");
    if (arrows.tellp() > 0) {
        svg_.path(arrows.str(), "white", detail ? 1.7 : 2.2, "none", false, "direction");
    }
}

void RouteMap::labelRoute(size_t index) const {
    const auto& nodes = paths_[index].nodes_;
    if (nodes.size() <= 2) {
        return;
    }
    size_t run = 0;
    size_t longest = 0;
    size_t middle = 0;
    for (size_t step = 1; step < nodes.size(); ++step) {
        const EdgeID edge{nodes[step - 1], nodes[step]};
        const auto delta = points_[edge.first] - points_[edge.second];
        if (lanes_.at(road(edge)).size() > 1 || std::hypot(delta.x, delta.y) < 80) {
            run = 0;
            continue;
        }
        if (++run > longest) {
            longest = run;
            middle = step - run / 2;
        }
    }
    if (longest == 0) {
        return;
    }
    const auto point = (points_[nodes[middle - 1]] + points_[nodes[middle]]) * 0.5;
    const auto name = "P" + std::to_string(index);
    const double width = 24 + 12 * name.size();
    svg_.rect({point.x - width / 2 - 2, point.y - 18, width + 4, 36}, "white", 10);
    svg_.rect({point.x - width / 2, point.y - 16, width, 32}, routeColor(index), 8);
    svg_.text({point.x, point.y + 7}, name, 19, "white", 700, "middle", "route-label");
}

void RouteMap::endpoints() const {
    const bool large = area_.width > 700;
    const double radius = large ? 15 : 10;
    const bool same = query_.src_node == query_.tgt_node;
    for (auto node : {query_.src_node, query_.tgt_node}) {
        const bool start = node == query_.src_node;
        const auto point = points_.at(node);
        drawEndpoint(svg_, point, start, radius);
        const auto name = (same ? "S/T  " : start ? "S  " : "T  ") + std::to_string(node);
        const double size = large ? 18 : 14;
        const double width = size * (name.size() * 0.62 + 1.2);
        const double x = std::clamp(point.x + (start ? -1 : 1) * (width / 2 + radius + 8),
                                    width / 2 + 3, area_.width - width / 2 - 3);
        // 向端点邻边较少的一侧放置标注，避免挡住进出方向。
        double vertical = 0;
        for (const auto& path : paths_) {
            if (path.size() > 1) {
                const auto adjacent = path.nodes_[start ? 1 : path.size() - 2];
                vertical += points_[adjacent].y - point.y;
            }
        }
        const double y = point.y + (vertical <= 0 ? 1 : -1) * (radius + 18);
        const auto fill = start ? "#057557" : "#c62941";
        svg_.rect({x - width / 2, y - size, width, size * 1.6}, fill, 6);
        svg_.text({x, y + size * 0.16}, name, size, "white", 700, "middle");
        if (same) {
            break;
        }
    }
}

void RouteMap::draw(Point origin, std::optional<size_t> focus) {
    svg_.rect({origin.x, origin.y, area_.width, area_.height}, "#f7f9fc", 12, "#dce4ec");
    svg_.beginViewport({origin.x, origin.y, area_.width, area_.height});
    svg_.useNetwork();
    if (focus) {
        // 对照图仅保留先前路径的虚线轮廓。
        for (size_t index = 0; index < *focus; ++index) {
            auto ghost = commands();
            ghost << 'M';
            for (auto node : paths_[index].nodes_) {
                ghost << points_.at(node);
            }
            svg_.path(ghost.str(), "#96a3b6", 3, "none", true);
        }
        route(*focus, true);
    } else {
        if (lanes_.empty()) {
            prepareLanes();
        }
        for (size_t index = 0; index < paths_.size(); ++index) {
            route(index, false);
        }
        for (size_t index = 0; index < paths_.size(); ++index) {
            labelRoute(index);
        }
    }
    if (options_.show_node_id) {
        for (size_t id = 0; id < points_.size(); ++id) {
            const auto point = points_[id];
            if (point.x > 0 && point.x < area_.width && point.y > 0 && point.y < area_.height &&
                id != static_cast<size_t>(query_.src_node) &&
                id != static_cast<size_t>(query_.tgt_node)) {
                svg_.text(point + Point{7, -8}, std::to_string(id), 13, "#334155", 600, "start",
                          "node-id");
            }
        }
    }
    endpoints();
    svg_.endViewport();
}
}
