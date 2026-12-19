# 给 D 的 AI 助手：只完成 M1 统计与图表设计交接

使用者是吴宇萱（学号 26123339，D）。项目是 C++17 学生成绩管理系统。本次只完成 **M1 设计与公共接口**，不实现统计或绘图函数。先读取现有 `docs/D-统计口径说明.md`、`docs/D-图表输出规格.md`、A 的 `include/model.h`、`include/list.h`，以及 `AI开发说明-学生成绩管理系统.md` 第 3.6、3.7 节。

## 当前事实与修改范围

- D 的统计口径和图表规格文档已经提交。
- `include/chart.h` 是空文件；`include/service_stat.h` 尚不存在，导致 A 的 `include/service.h` 无法包含统计接口。
- 本次可修改：`include/service_stat.h`、`include/chart.h`、`docs/D-统计口径说明.md`、`docs/D-图表输出规格.md`。若确有需要，可新增一份 D 的 M1 接口交接记录。
- 不修改 A/B/C 的代码和数据，不新增 `.cpp` 功能实现，不创建新的公共类型或函数。若冻结接口本身有冲突，先写明方案并交 A 和全组确认。

## 要完成的 M1 内容

### 1. 统计公共头文件

按总说明第 3.6 节原样建立 `include/service_stat.h`，包含 `list.h`，声明：

- `SubjectRate`：`subject`、`validCount`、`averageScore`、`fullScore`、`rate`、`passRate`。
- `ExamStats`：`examId`、`validCount`、`averageTotal`、`maxTotal`、`minTotal`、`passRate`、`distribution[5]`、`subjects[SUBJECT_COUNT]`。
- `TrendPoint`：`examId`、`averageScore`、`rate`、`rank`。
- `namespace stats` 中的 `calcExamStats`、`calcSubjectStats`、`calcStudentTrend`、`calcClassTrend`、`findWeakSubjects`、`rankProgress` 六个函数。名称、返回类型、参数顺序、`const` 和数组形式必须与第 3.6 节一致。

不要在统计头文件中重定义 `SubjectIndex`、`SUBJECT_COUNT`、链表类或 `Result`。

### 2. 图表公共头文件

按总说明第 3.7 节补全 `include/chart.h`：

```cpp
#pragma once
#include <string>
#include "service_stat.h"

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
```

### 3. 统一统计口径与图表规格

逐项核对 D 的两份现有文档，至少处理这些不一致或待决点：

1. `averageTotal` 目前写“只统计总分大于 0 的学生”，会排除成绩完整但九科全为有效零分的学生；总排名规则却允许完整零分。提出统一分母与有效记录定义，明确 `validCount`、平均分、最高最低、及格率和分数段是否使用同一人群。需全组确认后才标为冻结。
2. `calcStudentTrend`、`calcClassTrend` 对缺考、该场不考、没有成绩记录时如何处理：是跳过点还是填 0？用当前 `TrendPoint` 字段能否准确表达？给出一套可实现的规则，避免把缺考误当有效零分。
3. 现有图表规格同时写了“`count <= 0` 返回 `false`”和“空数据生成提示页面并返回 `true`”。选定一个契约，使输出文件行为和返回值一致。
4. 雷达图对缺考或不考科目显示 0 容易被理解为有效零分；明确标签或图例规则。九科名称优先复用 A 的 `SUBJECT_NAMES`，若有理由另设数组，先说明与公共顺序如何保持一致。
5. 保留 D 已写好的阈值、排名、除零和 HTML 文本转义规则；对仍需小组讨论的规则列出建议、理由和待确认状态，不以 AI 的判断冒充全组决议。

### 4. 交接给 A/C

写明每个统计结果类型和函数的输入、输出、缺科行为、无数据行为；说明 C 的菜单如何调用统计接口和图表接口。只描述接口交接，不宣称 M2/M3 功能已经实现。

## 自查与提交

- 使用 C++17 对包含 `service_stat.h`、`chart.h`、`service.h` 的最小源文件做语法检查；只检查声明，不把未实现函数做链接测试。
- 对照总说明第 3.6、3.7 节检查全部签名；列出与旧 D 文档不同的规则和仍需组长确认的问题。
- 展示修改文件、语法检查结果、待确认清单。由吴宇萱本人复核并用自己的 Git 账号提交，提交说明写明具体改动。
- M1 不要求在此任务中完成 `service_stat.cpp`、`chart.cpp`、完整程序链接或创建 `M1` tag；tag 由组长在全组评审后统一处理。
