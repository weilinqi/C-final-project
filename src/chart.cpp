#include "chart.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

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

#ifdef _WIN32
using NativePath = std::wstring;

// Windows 下 std::ofstream 的 char* 路径按 ANSI 代码页解释，UTF-8 中文会乱码；
// 统一转 UTF-16 后用宽字符文件 API 打开，保证中文路径按预期名称落盘。
NativePath toNativePath(const std::string& utf8) {
    if (utf8.empty()) return L"";
    const int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(),
                                        static_cast<int>(utf8.size()), nullptr, 0);
    if (len <= 0) return L"";
    std::wstring wide(static_cast<std::size_t>(len), L'\0');
    if (MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(),
                            static_cast<int>(utf8.size()), &wide[0], len) <= 0) {
        return L"";
    }
    return wide;
}

bool nativeFileExists(const NativePath& p) {
    FILE* f = _wfopen(p.c_str(), L"rb");
    if (f == nullptr) return false;
    std::fclose(f);
    return true;
}

bool nativeRemove(const NativePath& p) { return _wremove(p.c_str()) == 0; }
bool nativeRename(const NativePath& from, const NativePath& to) {
    return _wrename(from.c_str(), to.c_str()) == 0;
}
FILE* nativeOpenWrite(const NativePath& p) { return _wfopen(p.c_str(), L"wb"); }
#else
using NativePath = std::string;

NativePath toNativePath(const std::string& utf8) { return utf8; }

bool nativeFileExists(const NativePath& p) {
    FILE* f = std::fopen(p.c_str(), "rb");
    if (f == nullptr) return false;
    std::fclose(f);
    return true;
}

bool nativeRemove(const NativePath& p) { return std::remove(p.c_str()) == 0; }
bool nativeRename(const NativePath& from, const NativePath& to) {
    return std::rename(from.c_str(), to.c_str()) == 0;
}
FILE* nativeOpenWrite(const NativePath& p) { return std::fopen(p.c_str(), "wb"); }
#endif

// 本轮独占临时/备份名：时间刻度 + 进程内递增计数 + 候选探测，
// 绝不复用或删除固定的 .tmp/.bak，避免误伤同目录无关文件。
unsigned long long uniqueStamp() {
    static unsigned long long counter = 0;
    ++counter;
    const unsigned long long tick = static_cast<unsigned long long>(
        std::chrono::steady_clock::now().time_since_epoch().count());
    return tick ^ (counter * 0x9e3779b97f4a7c15ULL);
}

bool pickExclusiveNames(const NativePath& path, NativePath& tmp, NativePath& bak) {
    const unsigned long long stamp = uniqueStamp();
    const NativePath suffixTmp = toNativePath(".tmp");
    const NativePath suffixBak = toNativePath(".bak");
    for (unsigned int attempt = 0; attempt < 64; ++attempt) {
        std::ostringstream tag;
        tag << ".dchart-" << stamp << "-" << attempt;
        const NativePath suffix = toNativePath(tag.str());
        const NativePath candTmp = path + suffix + suffixTmp;
        const NativePath candBak = path + suffix + suffixBak;
        if (!nativeFileExists(candTmp) && !nativeFileExists(candBak)) {
            tmp = candTmp;
            bak = candBak;
            return true;
        }
    }
    return false;
}

// 写本轮独占临时文件并核对写入/关闭结果，再以本轮独占备份替换目标；
// 失败时只清理本轮创建的文件并恢复已有目标，不触碰任何无关文件。
bool writeFileSafely(const std::string& path, const std::string& content) {
    if (path.empty()) return false;
    const NativePath nativePath = toNativePath(path);
    if (nativePath.empty()) return false;
    NativePath tmp, bak;
    if (!pickExclusiveNames(nativePath, tmp, bak)) return false;

    FILE* out = nativeOpenWrite(tmp);
    if (out == nullptr) return false;
    const bool wrote = content.empty() ||
                       (std::fwrite(content.data(), 1, content.size(), out) == content.size());
    const bool closed = (std::fclose(out) == 0);
    if (!wrote || !closed) {
        nativeRemove(tmp);
        return false;
    }

    bool hasBackup = false;
    if (nativeFileExists(nativePath)) {
        if (!nativeRename(nativePath, bak)) {
            nativeRemove(tmp);
            return false;
        }
        hasBackup = true;
    }
    if (!nativeRename(tmp, nativePath)) {
        if (hasBackup) nativeRename(bak, nativePath);
        nativeRemove(tmp);
        return false;
    }
    if (hasBackup) nativeRemove(bak);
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
        if (!std::isfinite(points[i].averageScore) || !std::isfinite(points[i].rate)) {
            return false;
        }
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
    // 与双组雷达一致：按 subject 下标归一化到固定九轴，校验重复科目与数值有限性。
    SubjectRate byAxis[SUBJECT_COUNT];
    bool seen[SUBJECT_COUNT] = {false};
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        byAxis[i] = SubjectRate{};
        byAxis[i].subject = static_cast<SubjectIndex>(i);
    }
    int validAxes = 0;
    for (int i = 0; i < axes; ++i) {
        const int subject = static_cast<int>(rates[i].subject);
        if (subject < 0 || subject >= SUBJECT_COUNT || seen[subject]) return false;
        if (rates[i].validCount < 0) return false;
        if (!std::isfinite(rates[i].fullScore) || !std::isfinite(rates[i].averageScore) ||
            !std::isfinite(rates[i].rate) || !std::isfinite(rates[i].maxScore) ||
            !std::isfinite(rates[i].minScore)) {
            return false;
        }
        seen[subject] = true;
        byAxis[subject] = rates[i];
        if (rates[i].validCount > 0) ++validAxes;
    }
    if (validAxes == 0) return false; // 全无有效数据：不生成误导图表

    const double cx = 400.0, cy = 300.0, radius = 210.0;
    const double step = 40.0;
    const double pi = 3.14159265358979323846;

    std::ostringstream svg;
    svg << "<svg viewBox=\"0 0 800 620\" xmlns=\"http://www.w3.org/2000/svg\" "
           "font-family=\"Microsoft YaHei, SimHei, sans-serif\">\n";
    svg << "<rect x=\"0\" y=\"0\" width=\"800\" height=\"620\" fill=\"#ffffff\"/>\n";
    svg << "<text x=\"400\" y=\"32\" text-anchor=\"middle\" font-size=\"20\" "
           "fill=\"#1f2937\">" << escapeHtml(title) << "</text>\n";
    svg << "<text x=\"400\" y=\"56\" text-anchor=\"middle\" font-size=\"13\" "
           "fill=\"#4b5563\">对象：" << escapeHtml(studentName) << "</text>\n";

    // 五层正多边形网格（固定九科顺序，与双组雷达一致）
    for (int level = 1; level <= 5; ++level) {
        const double r = radius * level / 5.0;
        svg << "<polygon fill=\"none\" stroke=\"#d0d7e5\" stroke-width=\"1\" points=\"";
        for (int i = 0; i < SUBJECT_COUNT; ++i) {
            const double theta = (-90.0 + i * step) * pi / 180.0;
            const double x = cx + r * std::cos(theta);
            const double y = cy + r * std::sin(theta);
            if (i > 0) svg << " ";
            svg << fmt1(x) << "," << fmt1(y);
        }
        svg << "\"/>\n";
    }
    // 轴线与科目标签
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        const double theta = (-90.0 + i * step) * pi / 180.0;
        const double x = cx + radius * std::cos(theta);
        const double y = cy + radius * std::sin(theta);
        svg << "<line x1=\"" << fmt1(cx) << "\" y1=\"" << fmt1(cy) << "\" x2=\""
            << fmt1(x) << "\" y2=\"" << fmt1(y) << "\" stroke=\"#d0d7e5\" stroke-width=\"1\"/>\n";
        const double lx = cx + (radius + 28.0) * std::cos(theta);
        const double ly = cy + (radius + 28.0) * std::sin(theta);
        const bool noData = (byAxis[i].validCount == 0);
        svg << "<text x=\"" << fmt1(lx) << "\" y=\"" << fmt1(ly + 4)
            << "\" text-anchor=\"middle\" font-size=\"12\" fill=\"#374151\">"
            << escapeHtml(SUBJECT_NAMES[i]);
        if (noData) svg << "（无数据）";
        svg << "</text>\n";
    }

    // 得分率多边形：无数据科目半径取 0，单独画空心点与"无数据"标注
    svg << "<polygon fill=\"rgba(43,127,255,0.25)\" stroke=\"#2b7fff\" stroke-width=\"2.5\" points=\"";
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        const double theta = (-90.0 + i * step) * pi / 180.0;
        const double ratio = (byAxis[i].validCount > 0)
                                 ? clampValue(byAxis[i].rate, 0.0, 1.0)
                                 : 0.0;
        const double x = cx + radius * ratio * std::cos(theta);
        const double y = cy + radius * ratio * std::sin(theta);
        if (i > 0) svg << " ";
        svg << fmt1(x) << "," << fmt1(y);
    }
    svg << "\"/>\n";

    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        const double theta = (-90.0 + i * step) * pi / 180.0;
        const bool noData = (byAxis[i].validCount == 0);
        const double ratio = noData ? 0.0 : clampValue(byAxis[i].rate, 0.0, 1.0);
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
