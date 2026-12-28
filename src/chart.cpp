#include "chart.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

// M3 图表导出实现：UTF-8、HTML 内嵌手写 SVG、零外部依赖。
// 规格依据：docs/D-图表输出规格.md、A《给 D 的 M3 任务说明》第六节。
// 本模块只接收统计结果数组，不遍历链表、不读写数据文件、不调用 query::* 或 stats::*。

namespace {

std::string escapeHtml(const std::string& text) {
    std::string out;
    out.reserve(text.size() + 16);
    for (char c : text) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c; break;
        }
    }
    return out;
}

double clampValue(double value, double low, double high) {
    if (!std::isfinite(value)) return low;
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

std::string fmt1(double value) {
    if (!std::isfinite(value)) value = 0.0;
    std::ostringstream os;
    os << std::fixed << std::setprecision(1) << value;
    return os.str();
}

bool fileExists(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    return in.good();
}

// 先写临时文件并确认 flush 成功，再以备份方式替换目标；失败时清理临时文件并恢复已有文件。
bool writeFileSafely(const std::string& path, const std::string& content) {
    if (path.empty()) return false;
    const std::string tmp = path + ".tmp";
    const std::string bak = path + ".bak";
    std::remove(tmp.c_str());

    {
        std::ofstream out(tmp.c_str(), std::ios::binary | std::ios::trunc);
        if (!out.good()) return false;
        out << content;
        out.flush();
        if (!out.good()) {
            std::remove(tmp.c_str());
            return false;
        }
    }

    bool hasBackup = false;
    if (fileExists(path)) {
        std::remove(bak.c_str());
        if (std::rename(path.c_str(), bak.c_str()) != 0) {
            std::remove(tmp.c_str());
            return false;
        }
        hasBackup = true;
    }
    if (std::rename(tmp.c_str(), path.c_str()) != 0) {
        if (hasBackup) std::rename(bak.c_str(), path.c_str());
        std::remove(tmp.c_str());
        return false;
    }
    if (hasBackup) std::remove(bak.c_str());
    return true;
}

} // namespace

bool chart::exportTrendHtml(const std::string& filePath,
                            const std::string& title,
                            const TrendPoint points[],
                            int count) {
    if (points == nullptr || count <= 0) return false;

    double maxScore = 0.0;
    int validCount = 0;
    for (int i = 0; i < count; ++i) {
        if (points[i].rank < 0) continue; // 无数据点不参与纵轴上限
        if (!std::isfinite(points[i].averageScore)) return false;
        if (points[i].averageScore > maxScore) maxScore = points[i].averageScore;
        ++validCount;
    }
    if (validCount == 0) return false; // 零有效数据：不生成误导图表

    double yMax = maxScore * 1.1;
    if (!std::isfinite(yMax) || yMax <= 0.0) yMax = 1.0;

    const double left = 80.0, top = 60.0, right = 850.0, bottom = 420.0;
    const double width = right - left, height = bottom - top;
    const int labelEvery = count > 8 ? (count + 7) / 8 : 1;

    std::ostringstream svg;
    svg << "<svg viewBox=\"0 0 900 480\" xmlns=\"http://www.w3.org/2000/svg\" "
           "font-family=\"Microsoft YaHei, SimHei, sans-serif\">\n";
    svg << "<rect x=\"0\" y=\"0\" width=\"900\" height=\"480\" fill=\"#ffffff\"/>\n";
    svg << "<text x=\"450\" y=\"32\" text-anchor=\"middle\" font-size=\"20\" "
           "fill=\"#1f2937\">" << escapeHtml(title) << "</text>\n";

    // 网格线与纵轴刻度（0%、25%、50%、75%、100%）
    for (int k = 0; k <= 4; ++k) {
        const double ratio = k * 0.25;
        const double y = bottom - ratio * height;
        svg << "<line x1=\"" << left << "\" y1=\"" << fmt1(y) << "\" x2=\"" << right
            << "\" y2=\"" << fmt1(y) << "\" stroke=\"#e5e7eb\" stroke-width=\"1\"/>\n";
        svg << "<text x=\"" << (left - 10) << "\" y=\"" << fmt1(y + 4)
            << "\" text-anchor=\"end\" font-size=\"11\" fill=\"#6b7280\">"
            << fmt1(yMax * ratio) << "</text>\n";
    }
    svg << "<line x1=\"" << left << "\" y1=\"" << top << "\" x2=\"" << left
        << "\" y2=\"" << bottom << "\" stroke=\"#9ca3af\" stroke-width=\"1.5\"/>\n";
    svg << "<line x1=\"" << left << "\" y1=\"" << bottom << "\" x2=\"" << right
        << "\" y2=\"" << bottom << "\" stroke=\"#9ca3af\" stroke-width=\"1.5\"/>\n";

    // 折线分段：仅在连续有效点之间连线，无数据点断开
    int segStart = -1;
    for (int i = 0; i <= count; ++i) {
        const bool valid = (i < count) && (points[i].rank >= 0);
        if (valid && segStart < 0) segStart = i;
        if (!valid && segStart >= 0) {
            const int segEnd = i - 1;
            if (segEnd > segStart) {
                svg << "<polyline fill=\"none\" stroke=\"#2b7fff\" stroke-width=\"2.5\" points=\"";
                for (int j = segStart; j <= segEnd; ++j) {
                    const double x = (count == 1) ? (left + width / 2.0)
                                                  : (left + j * width / (count - 1));
                    const double y = bottom - (points[j].averageScore / yMax) * height;
                    if (j > segStart) svg << " ";
                    svg << fmt1(x) << "," << fmt1(y);
                }
                svg << "\"/>\n";
            }
            segStart = -1;
        }
    }

    // 数据点、标注与横轴考试编号
    for (int i = 0; i < count; ++i) {
        const TrendPoint& p = points[i];
        const double x = (count == 1) ? (left + width / 2.0)
                                      : (left + i * width / (count - 1));
        if (i % labelEvery == 0 || i == count - 1) {
            svg << "<text x=\"" << fmt1(x) << "\" y=\"" << (bottom + 20)
                << "\" text-anchor=\"middle\" font-size=\"11\" fill=\"#374151\">"
                << escapeHtml(p.examId) << "</text>\n";
        }
        if (p.rank < 0) {
            const double y = bottom - 12.0;
            svg << "<circle cx=\"" << fmt1(x) << "\" cy=\"" << fmt1(y)
                << "\" r=\"4\" fill=\"#ffffff\" stroke=\"#2b7fff\" stroke-width=\"2\"/>\n";
            svg << "<text x=\"" << fmt1(x) << "\" y=\"" << fmt1(y - 10)
                << "\" text-anchor=\"middle\" font-size=\"10\" fill=\"#b45309\">"
                << "缺考/无数据</text>\n";
            continue;
        }
        const double y = bottom - (p.averageScore / yMax) * height;
        svg << "<circle cx=\"" << fmt1(x) << "\" cy=\"" << fmt1(y)
            << "\" r=\"4\" fill=\"#2b7fff\"/>\n";

        const bool below = (count > 6) && (i % 2 == 1);
        const double ty = below ? (y + 18.0) : (y - 12.0);
        svg << "<text x=\"" << fmt1(x) << "\" y=\"" << fmt1(ty)
            << "\" text-anchor=\"middle\" font-size=\"10\" fill=\"#1f2937\">"
            << fmt1(p.averageScore) << " (" << fmt1(clampValue(p.rate, 0.0, 1.0) * 100.0)
            << "%)";
        if (p.rank > 0) svg << " 第" << p.rank << "名";
        else svg << " 无排名";
        svg << "</text>\n";
    }

    svg << "<text x=\"450\" y=\"462\" text-anchor=\"middle\" font-size=\"11\" "
           "fill=\"#6b7280\">纵轴：分数；标注含得分率与名次。空心点表示该场缺考或无数据，不计入折线。</text>\n";
    svg << "</svg>\n";

    std::ostringstream html;
    html << "<!DOCTYPE html>\n<html lang=\"zh-CN\">\n<head>\n<meta charset=\"UTF-8\">\n"
         << "<title>" << escapeHtml(title) << "</title>\n</head>\n<body>\n"
         << "<h2>" << escapeHtml(title) << "</h2>\n"
         << svg.str()
         << "<p>说明：本图由学生成绩管理系统导出，横轴为考试，纵轴为分数或得分率。"
            "空心点表示该场缺考或无数据，不计入折线。</p>\n</body>\n</html>\n";
    return writeFileSafely(filePath, html.str());
}

bool chart::exportRadarHtml(const std::string& filePath,
                            const std::string& title,
                            const std::string& studentName,
                            const SubjectRate rates[],
                            int count) {
    if (rates == nullptr || count <= 0) return false;
    const int axes = count < SUBJECT_COUNT ? count : SUBJECT_COUNT;
    int validAxes = 0;
    for (int i = 0; i < axes; ++i) {
        if (rates[i].subject < 0 || rates[i].subject >= SUBJECT_COUNT) return false;
        if (rates[i].validCount > 0) {
            if (!std::isfinite(rates[i].rate)) return false;
            ++validAxes;
        }
    }
    if (validAxes == 0) return false; // 全无有效数据：不生成误导图表

    const double cx = 400.0, cy = 300.0, radius = 210.0;
    const double step = (axes == SUBJECT_COUNT) ? 40.0 : (360.0 / axes);
    const double pi = 3.14159265358979323846;

    std::ostringstream svg;
    svg << "<svg viewBox=\"0 0 800 620\" xmlns=\"http://www.w3.org/2000/svg\" "
           "font-family=\"Microsoft YaHei, SimHei, sans-serif\">\n";
    svg << "<rect x=\"0\" y=\"0\" width=\"800\" height=\"620\" fill=\"#ffffff\"/>\n";
    svg << "<text x=\"400\" y=\"32\" text-anchor=\"middle\" font-size=\"20\" "
           "fill=\"#1f2937\">" << escapeHtml(title) << "</text>\n";
    svg << "<text x=\"400\" y=\"56\" text-anchor=\"middle\" font-size=\"13\" "
           "fill=\"#4b5563\">对象：" << escapeHtml(studentName) << "</text>\n";

    // 五层正多边形网格
    for (int level = 1; level <= 5; ++level) {
        const double r = radius * level / 5.0;
        svg << "<polygon fill=\"none\" stroke=\"#d0d7e5\" stroke-width=\"1\" points=\"";
        for (int i = 0; i < axes; ++i) {
            const double theta = (-90.0 + i * step) * pi / 180.0;
            const double x = cx + r * std::cos(theta);
            const double y = cy + r * std::sin(theta);
            if (i > 0) svg << " ";
            svg << fmt1(x) << "," << fmt1(y);
        }
        svg << "\"/>\n";
    }
    // 轴线与科目标签
    for (int i = 0; i < axes; ++i) {
        const double theta = (-90.0 + i * step) * pi / 180.0;
        const double x = cx + radius * std::cos(theta);
        const double y = cy + radius * std::sin(theta);
        svg << "<line x1=\"" << fmt1(cx) << "\" y1=\"" << fmt1(cy) << "\" x2=\""
            << fmt1(x) << "\" y2=\"" << fmt1(y) << "\" stroke=\"#d0d7e5\" stroke-width=\"1\"/>\n";
        const double lx = cx + (radius + 28.0) * std::cos(theta);
        const double ly = cy + (radius + 28.0) * std::sin(theta);
        const bool noData = (rates[i].validCount == 0);
        svg << "<text x=\"" << fmt1(lx) << "\" y=\"" << fmt1(ly + 4)
            << "\" text-anchor=\"middle\" font-size=\"12\" fill=\"#374151\">"
            << escapeHtml(SUBJECT_NAMES[rates[i].subject]);
        if (noData) svg << "（无数据）";
        svg << "</text>\n";
    }

    // 得分率多边形：无数据科目半径取 0，单独画空心点与"无数据"标注
    svg << "<polygon fill=\"rgba(43,127,255,0.25)\" stroke=\"#2b7fff\" stroke-width=\"2.5\" points=\"";
    for (int i = 0; i < axes; ++i) {
        const double theta = (-90.0 + i * step) * pi / 180.0;
        const double ratio = (rates[i].validCount > 0)
                                 ? clampValue(rates[i].rate, 0.0, 1.0)
                                 : 0.0;
        const double x = cx + radius * ratio * std::cos(theta);
        const double y = cy + radius * ratio * std::sin(theta);
        if (i > 0) svg << " ";
        svg << fmt1(x) << "," << fmt1(y);
    }
    svg << "\"/>\n";

    for (int i = 0; i < axes; ++i) {
        const double theta = (-90.0 + i * step) * pi / 180.0;
        const bool noData = (rates[i].validCount == 0);
        const double ratio = noData ? 0.0 : clampValue(rates[i].rate, 0.0, 1.0);
        const double x = cx + radius * ratio * std::cos(theta);
        const double y = cy + radius * ratio * std::sin(theta);
        if (noData) {
            svg << "<circle cx=\"" << fmt1(x) << "\" cy=\"" << fmt1(y)
                << "\" r=\"4\" fill=\"#ffffff\" stroke=\"#2b7fff\" stroke-width=\"2\"/>\n";
            svg << "<text x=\"" << fmt1(x + 8) << "\" y=\"" << fmt1(y - 6)
                << "\" font-size=\"10\" fill=\"#b45309\">无数据</text>\n";
        } else {
            svg << "<circle cx=\"" << fmt1(x) << "\" cy=\"" << fmt1(y)
                << "\" r=\"4\" fill=\"#2b7fff\"/>\n";
            svg << "<text x=\"" << fmt1(x + 8) << "\" y=\"" << fmt1(y - 6)
                << "\" font-size=\"10\" fill=\"#1f2937\">"
                << fmt1(ratio * 100.0) << "%</text>\n";
        }
    }

    svg << "<text x=\"400\" y=\"590\" text-anchor=\"middle\" font-size=\"11\" "
           "fill=\"#6b7280\">实心点为有效成绩；空心并标注“无数据”的科目表示该场缺考或不考，不是 0 分。</text>\n";
    svg << "</svg>\n";

    std::ostringstream html;
    html << "<!DOCTYPE html>\n<html lang=\"zh-CN\">\n<head>\n<meta charset=\"UTF-8\">\n"
         << "<title>" << escapeHtml(title) << "</title>\n</head>\n<body>\n"
         << "<h2>" << escapeHtml(title) << "</h2>\n"
         << "<p>对象：" << escapeHtml(studentName) << "</p>\n"
         << svg.str()
         << "<p>说明：雷达图按九科得分率绘制。空心并标注“无数据”的科目表示该场缺考或不考，"
            "不是 0 分。</p>\n</body>\n</html>\n";
    return writeFileSafely(filePath, html.str());
}

bool chart::exportRadarHtml(const std::string& filePath,
                            const std::string& title,
                            const std::string& studentName,
                            const SubjectRate studentRates[],
                            const std::string& className,
                            const SubjectRate classRates[],
                            int count) {
    if (studentRates == nullptr || classRates == nullptr || count <= 0) return false;
    const int axes = count < SUBJECT_COUNT ? count : SUBJECT_COUNT;

    // 两组数据按公共科目下标归一化到固定九轴，避免顺序或长度差异造成系列错位。
    SubjectRate studentByAxis[SUBJECT_COUNT];
    SubjectRate classByAxis[SUBJECT_COUNT];
    bool seenStudent[SUBJECT_COUNT] = {false};
    bool seenClass[SUBJECT_COUNT] = {false};
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        studentByAxis[i] = SubjectRate{};
        classByAxis[i] = SubjectRate{};
        studentByAxis[i].subject = static_cast<SubjectIndex>(i);
        classByAxis[i].subject = static_cast<SubjectIndex>(i);
    }

    auto finiteFields = [](const SubjectRate& r) {
        return std::isfinite(r.fullScore) && std::isfinite(r.averageScore) &&
               std::isfinite(r.rate) && std::isfinite(r.maxScore) &&
               std::isfinite(r.minScore);
    };

    for (int i = 0; i < axes; ++i) {
        const int si = static_cast<int>(studentRates[i].subject);
        const int ci = static_cast<int>(classRates[i].subject);
        if (si < 0 || si >= SUBJECT_COUNT || ci < 0 || ci >= SUBJECT_COUNT) return false;
        if (seenStudent[si] || seenClass[ci]) return false;
        if (!finiteFields(studentRates[i]) || !finiteFields(classRates[i])) return false;
        seenStudent[si] = true;
        seenClass[ci] = true;
        studentByAxis[si] = studentRates[i];
        classByAxis[ci] = classRates[i];
    }

    int studentValid = 0;
    int classValid = 0;
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        if (studentByAxis[i].validCount > 0) ++studentValid;
        if (classByAxis[i].validCount > 0) ++classValid;
    }
    if (studentValid == 0 && classValid == 0) return false;

    const double cx = 400.0, cy = 330.0, radius = 195.0;
    const double step = 360.0 / SUBJECT_COUNT;
    const double pi = 3.14159265358979323846;
    auto pointAt = [&](double r, int i, double& x, double& y) {
        const double theta = (-90.0 + i * step) * pi / 180.0;
        x = cx + r * std::cos(theta);
        y = cy + r * std::sin(theta);
    };

    std::ostringstream svg;
    svg << "<svg viewBox=\"0 0 800 660\" xmlns=\"http://www.w3.org/2000/svg\" "
           "font-family=\"Microsoft YaHei, SimHei, sans-serif\">\n";
    svg << "<rect x=\"0\" y=\"0\" width=\"800\" height=\"660\" fill=\"#ffffff\"/>\n";
    svg << "<text x=\"400\" y=\"32\" text-anchor=\"middle\" font-size=\"20\" "
           "fill=\"#1f2937\">" << escapeHtml(title) << "</text>\n";
    svg << "<text x=\"400\" y=\"56\" text-anchor=\"middle\" font-size=\"13\" "
           "fill=\"#4b5563\">个人：" << escapeHtml(studentName)
        << "　所属班级：" << escapeHtml(className) << "</text>\n";

    // 图例：蓝色实线为个人，橙色虚线为班级。
    svg << "<line x1=\"205\" y1=\"80\" x2=\"240\" y2=\"80\" stroke=\"#2b7fff\" stroke-width=\"3\"/>\n"
        << "<circle cx=\"222\" cy=\"80\" r=\"4\" fill=\"#2b7fff\"/>\n"
        << "<text x=\"248\" y=\"84\" font-size=\"13\" fill=\"#1f2937\">个人："
        << escapeHtml(studentName) << "</text>\n"
        << "<line x1=\"445\" y1=\"80\" x2=\"480\" y2=\"80\" stroke=\"#f59e0b\" "
           "stroke-width=\"3\" stroke-dasharray=\"6,3\"/>\n"
        << "<circle cx=\"462\" cy=\"80\" r=\"4\" fill=\"#f59e0b\"/>\n"
        << "<text x=\"488\" y=\"84\" font-size=\"13\" fill=\"#1f2937\">班级："
        << escapeHtml(className) << "</text>\n";

    // 五层正多边形网格、轴线与九科名称（来自公共科目顺序）。
    for (int level = 1; level <= 5; ++level) {
        const double r = radius * level / 5.0;
        svg << "<polygon fill=\"none\" stroke=\"#d0d7e5\" stroke-width=\"1\" points=\"";
        for (int i = 0; i < SUBJECT_COUNT; ++i) {
            double x = 0.0, y = 0.0;
            pointAt(r, i, x, y);
            if (i > 0) svg << " ";
            svg << fmt1(x) << "," << fmt1(y);
        }
        svg << "\"/>\n";
    }
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        double x = 0.0, y = 0.0, lx = 0.0, ly = 0.0;
        pointAt(radius, i, x, y);
        pointAt(radius + 30.0, i, lx, ly);
        svg << "<line x1=\"" << fmt1(cx) << "\" y1=\"" << fmt1(cy) << "\" x2=\""
            << fmt1(x) << "\" y2=\"" << fmt1(y)
            << "\" stroke=\"#d0d7e5\" stroke-width=\"1\"/>\n";
        const bool bothEmpty = (studentByAxis[i].validCount == 0 &&
                                classByAxis[i].validCount == 0);
        svg << "<text x=\"" << fmt1(lx) << "\" y=\"" << fmt1(ly + 4)
            << "\" text-anchor=\"middle\" font-size=\"12\" fill=\"#374151\">"
            << escapeHtml(SUBJECT_NAMES[i]);
        if (bothEmpty) svg << "（无数据）";
        svg << "</text>\n";
    }

    // 双系列绘制：个人在上、班级在下分别标百分比或“无数据”，避免文字重叠。
    auto drawSeries = [&](const SubjectRate rates[], const std::string& color,
                          const std::string& fill, bool isStudent) {
        std::ostringstream out;
        out << "<polygon fill=\"" << fill << "\" stroke=\"" << color
            << "\" stroke-width=\"2.5\" points=\"";
        for (int i = 0; i < SUBJECT_COUNT; ++i) {
            const double ratio = (rates[i].validCount > 0)
                                     ? clampValue(rates[i].rate, 0.0, 1.0)
                                     : 0.0;
            double x = 0.0, y = 0.0;
            pointAt(radius * ratio, i, x, y);
            if (i > 0) out << " ";
            out << fmt1(x) << "," << fmt1(y);
        }
        out << "\"/>\n";
        for (int i = 0; i < SUBJECT_COUNT; ++i) {
            const bool noData = (rates[i].validCount == 0);
            const double ratio = noData ? 0.0 : clampValue(rates[i].rate, 0.0, 1.0);
            double x = 0.0, y = 0.0;
            pointAt(radius * ratio, i, x, y);
            if (noData) {
                out << "<circle cx=\"" << fmt1(x) << "\" cy=\"" << fmt1(y)
                    << "\" r=\"4\" fill=\"#ffffff\" stroke=\"" << color
                    << "\" stroke-width=\"2\"/>\n";
                const double ty = isStudent ? (y - 10.0) : (y + 18.0);
                out << "<text x=\"" << fmt1(x + 8.0) << "\" y=\"" << fmt1(ty)
                    << "\" font-size=\"10\" fill=\"#b45309\">无数据</text>\n";
            } else {
                out << "<circle cx=\"" << fmt1(x) << "\" cy=\"" << fmt1(y)
                    << "\" r=\"4\" fill=\"" << color << "\"/>\n";
                const double ty = isStudent ? (y - 8.0) : (y + 16.0);
                out << "<text x=\"" << fmt1(x + 8.0) << "\" y=\"" << fmt1(ty)
                    << "\" font-size=\"10\" fill=\"" << color << "\">"
                    << fmt1(ratio * 100.0) << "%</text>\n";
            }
        }
        return out.str();
    };

    svg << drawSeries(classByAxis, "#f59e0b", "rgba(245,158,11,0.18)", false);
    svg << drawSeries(studentByAxis, "#2b7fff", "rgba(43,127,255,0.20)", true);
    svg << "<text x=\"400\" y=\"630\" text-anchor=\"middle\" font-size=\"11\" "
           "fill=\"#6b7280\">九科按公共科目顺序绘制，半径为得分率 0～1；实心点为有效成绩，"
           "空心并标注“无数据”表示该场缺考或不考，不是 0 分。</text>\n";
    svg << "<text x=\"400\" y=\"648\" text-anchor=\"middle\" font-size=\"10\" "
           "fill=\"#6b7280\">个人有效科目 " << studentValid << " 科，班级有效科目 "
        << classValid << " 科；百分比按各系列有效成绩计算。</text>\n";
    svg << "</svg>\n";

    std::ostringstream html;
    html << "<!DOCTYPE html>\n<html lang=\"zh-CN\">\n<head>\n<meta charset=\"UTF-8\">\n"
         << "<title>" << escapeHtml(title) << "</title>\n</head>\n<body>\n"
         << "<h2>" << escapeHtml(title) << "</h2>\n"
         << "<p>个人：" << escapeHtml(studentName)
         << "；所属班级：" << escapeHtml(className) << "</p>\n"
         << svg.str()
         << "<p>说明：本图由学生成绩管理系统导出，按同一场考试比较个人与所属班级的九科得分率。"
            "空心并标注“无数据”的科目表示该场缺考或不考，不是 0 分。</p>\n</body>\n</html>\n";
    return writeFileSafely(filePath, html.str());
}
