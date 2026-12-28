#pragma once
#include <string>
#include "service_stat.h"

// 图表导出接口，单组接口来自 AI开发说明第 3.7 节，双组重载来自 docs/M3-公共接口与口径.md 第 5 节。
// 本文件只声明，不实现；图表函数只接收统计结果数组，不重新遍历链表、不读写数据文件。

namespace chart {

bool exportTrendHtml(const std::string& filePath,
                     const std::string& title,
                     const TrendPoint points[],
                     int count);

bool exportRadarHtml(const std::string& filePath,
                     const std::string& title,
                     const std::string& studentName,
                     const SubjectRate rates[],
                     int count);

// 个人与所属班级双组雷达对比，九科同轴，按公共科目顺序绘制两个系列与图例。
bool exportRadarHtml(const std::string& filePath,
                     const std::string& title,
                     const std::string& studentName,
                     const SubjectRate studentRates[],
                     const std::string& className,
                     const SubjectRate classRates[], int count);

}
