#pragma once
#include <string>
#include "service_stat.h"

// 图表导出接口，接口来自 AI开发说明第 3.7 节，名称/参数/返回类型均为冻结合同。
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

}
