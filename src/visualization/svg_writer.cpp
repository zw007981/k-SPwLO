#include "svg_writer.h"

#include <locale>

namespace k_spwlo::visualization {
namespace {
// 文本属于 XML 字符数据，不能直接插入标记字符。
void writeText(std::ostream& output, std::string_view value) {
    for (char character : value) {
        switch (character) {
            case '&':
                output << "&amp;";
                break;
            case '<':
                output << "&lt;";
                break;
            case '>':
                output << "&gt;";
                break;
            default:
                output << character;
        }
    }
}
}

SvgWriter::SvgWriter(const std::filesystem::path& file, double width, double height,
                     std::string_view title)
    : output_(file, std::ios::out | std::ios::trunc) {
    // 同名图从头重写，打开失败时给出实际目标路径。
    if (!output_) {
        throw std::ios_base::failure("Cannot open SVG file for writing at " + file.string());
    }
    output_.exceptions(std::ios::badbit | std::ios::failbit);
    output_.imbue(std::locale::classic());
    output_
        << R"(<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink")"
        << R"( xml:lang="zh-CN" width=")" << width << R"(" height=")" << height
        << R"(" viewBox="0 0 )" << width << ' ' << height
        << R"(" font-family="Arial, DejaVu Sans, Microsoft YaHei, PingFang SC, Noto Sans CJK SC, sans-serif">)"
        << "\n<title>";
    writeText(output_, title);
    output_ << "</title>\n";
}

void SvgWriter::finish() {
    output_ << "</svg>\n";
    output_.close();
}

void SvgWriter::beginGroup(std::string_view id) { output_ << "<g id=\"" << id << "\">\n"; }

void SvgWriter::endGroup() { output_ << "</g>\n"; }

void SvgWriter::beginViewport(Box area) {
    output_ << "<svg x=\"" << area.x << "\" y=\"" << area.y << "\" width=\"" << area.width
            << "\" height=\"" << area.height << "\" overflow=\"hidden\">\n";
}

void SvgWriter::endViewport() { output_ << "</svg>\n"; }

void SvgWriter::beginNetwork() { output_ << "<defs><g id=\"network\">\n"; }

void SvgWriter::endNetwork() { output_ << "</g></defs>\n"; }

void SvgWriter::useNetwork() { output_ << "<use xlink:href=\"#network\"/>\n"; }

void SvgWriter::rect(Box area, std::string_view fill, double radius, std::string_view border) {
    output_ << "<rect x=\"" << area.x << "\" y=\"" << area.y << "\" width=\"" << area.width
            << "\" height=\"" << area.height << "\" rx=\"" << radius << "\" fill=\"" << fill
            << "\" stroke=\"" << border << "\"/>\n";
}

void SvgWriter::circle(Point center, double radius, std::string_view fill, std::string_view border,
                       double width) {
    output_ << "<circle cx=\"" << center.x << "\" cy=\"" << center.y << "\" r=\"" << radius
            << "\" fill=\"" << fill << "\" stroke=\"" << border << "\" stroke-width=\"" << width
            << "\"/>\n";
}

void SvgWriter::path(std::string_view commands, std::string_view stroke, double width,
                     std::string_view fill, bool dashed, std::string_view category) {
    output_ << "<path d=\"" << commands << "\" stroke=\"" << stroke << "\" stroke-width=\"" << width
            << "\" stroke-linecap=\"round\" stroke-linejoin=\"round\" fill=\"" << fill << '"';
    if (dashed) {
        output_ << " stroke-dasharray=\"7 7\"";
    }
    if (!category.empty()) {
        output_ << " class=\"" << category << '"';
    }
    output_ << "/>\n";
}

void SvgWriter::text(Point position, std::string_view value, double size, std::string_view color,
                     int weight, std::string_view anchor, std::string_view category) {
    output_ << "<text x=\"" << position.x << "\" y=\"" << position.y << "\" font-size=\"" << size
            << "\" fill=\"" << color << "\" font-weight=\"" << weight << "\" text-anchor=\""
            << anchor << '"';
    if (!category.empty()) {
        output_ << " class=\"" << category << '"';
    }
    output_ << '>';
    writeText(output_, value);
    output_ << "</text>\n";
}
}
