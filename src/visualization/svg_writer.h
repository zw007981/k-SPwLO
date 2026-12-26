#pragma once

#include <filesystem>
#include <fstream>
#include <string_view>

namespace k_spwlo::visualization {
// 已投影到图像平面的坐标，纵轴向下。
struct Point {
    // 距离画布左边界的像素数。
    double x;
    // 距离画布上边界的像素数。
    double y;
};

// 矢量图中的矩形区域。
struct Box {
    // 左边界。
    double x;
    // 上边界。
    double y;
    // 宽度。
    double width;
    // 高度。
    double height;
};

// 仅输出静态 SVG，图元属性来自绘图器内部。
class SvgWriter {
public:
    // 打开文件并设置画布尺寸、文档标题和缺省字体。
    SvgWriter(const std::filesystem::path& file, double width, double height,
              std::string_view title);
    // 显式关闭以便向调用者报告写入错误。
    void finish();
    // 开始一个有标识的分组，便于浏览器定位。
    void beginGroup(std::string_view id);
    // 结束当前分组。
    void endGroup();
    // 在指定区域内绘制局部坐标，裁掉超出视野的路网。
    void beginViewport(Box area);
    // 返回外层坐标系。
    void endViewport();
    // 定义可在多个子图中复用的底图。
    void beginNetwork();
    // 结束底图定义。
    void endNetwork();
    // 在当前视野引用同一份路网。
    void useNetwork();
    // 绘制区域，可选边框和圆角。
    void rect(Box area, std::string_view fill, double radius = 0, std::string_view border = "none");
    // 在指定中心绘制圆形及可选描边。
    void circle(Point center, double radius, std::string_view fill,
                std::string_view border = "none", double width = 0);
    // 使用内部生成的路径命令绘制线或填充区域，支持虚线与分类。
    void path(std::string_view commands, std::string_view stroke, double width,
              std::string_view fill = "none", bool dashed = false, std::string_view category = {});
    // 在基线位置绘制转义后的文本，可指定字号、颜色、字重和锚点。
    void text(Point position, std::string_view value, double size, std::string_view color,
              int weight = 400, std::string_view anchor = "start", std::string_view category = {});

protected:
    // 直接写入目标文件，避免缓存整份文档。
    std::ofstream output_;
};
}
