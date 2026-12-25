# 学生成绩管理系统

> 高级语言程序设计课程设计｜C++17｜M2 阶段归档，剩余工作转入 M3

## 1. 项目简介

本项目是一个控制台版学生成绩管理系统，按九科成绩管理，不细分选择题、填空题等题型。

九科顺序固定为：

```text
语文、数学、英语、物理、化学、政治、历史、地理、生物
```

系统计划支持学生和考试管理、九科成绩增删改查、查询排序、总分与单科统计、多场考试趋势、学科强弱项分析，以及 HTML/SVG 图表导出。

核心数据使用手写单链表，数据使用文本文件加载和保存，不使用 STL 链表容器、STL 排序算法或第三方数据/绘图库。

## 2. 当前状态

2026-12-25，A 已确认按当前成果归档 M2，其余未完成工作转入 M3。实际归档范围、验证结果及后续分工见 [M2 归档与 M3 交接](docs/M2-归档与M3交接.md)。以下 M1 材料已具备。

- 项目目录和 Git 协作规范
- 九科成绩数据结构
- 三份数据文件格式
- 公共头文件和函数接口
- 功能模块图和数据模型图
- 三份正常样例数据和一组异常样例数据（B 已提交）
- README 和 M1 文档

> M1 场景、格式、模块图、样例及全部公共头文件已具备。B 的 `include/fileio.h`、D 的 `include/service_stat.h` 和 `include/chart.h` 已到位，真实头文件及现有源码语法检查、样例脚本检查通过。组内部分规则仍待评审，详见 [M1 集成状态检查与归档记录](docs/M1-集成状态检查.md)。文件读写、业务和统计实现及完整程序运行验证安排在后续阶段。

### A 的 M2 进展

A 已完成链表稳定排序支持、小数与缺考输入、输入结束处理、主动保存与退出保存的统一流程，85 项独立回归检查通过。入口与 B 现有文件模块的 27 项隔离冒烟检查通过，B 的正式文件实现与 D 的基础统计已到位，后续继续补齐 C 的考试、排序、排名和统计菜单并完成全量集成。接口及验证情况见 [A 的 M2 交接与验证记录](docs/A-M2-交接与验证.md)。

在项目根目录可运行 A 的独立回归。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-a-m2.ps1
```

### B 文件模块的 M2 验证补充

A 已在真实链表和正式文件实现上补测，文件模块 100 项、完整应用文件流程 29 项检查通过，覆盖保存重读、备份恢复、异常数据确认和菜单修改后的重启查询。测试与运行交接见 [B 的 M2 测试记录](docs/B-M2测试记录.md) 和 [编译运行说明](docs/B-编译运行说明.md)。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-b-m2.ps1
```

### A 的 M3 当前进度

已提供 [完整项目构建脚本](tools/build-project.ps1) 和 VS Code 默认项目构建/调试入口，支持 Debug、Release 及静态运行库构建；图表源码到位后自动接入。公共规则采用 [M3 接口与口径](docs/M3-公共接口与口径.md)，D 同步统计和图表声明实现，C 接入业务菜单。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\build-project.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\build-project.ps1 -Run
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\build-project.ps1 -Configuration Release -StaticRuntime
```

当前 Debug/Release 构建、A 的 85 项回归、A 源码静态分析和 GDB 入口断点通过。Release 在仅系统 PATH 的独立目录中完成加载、保存与重启验证。详见 [A 的 M3 进度与验收](docs/A-M3进度与验收.md)。

## 3. 功能目标

### 基础功能

- 从文件加载学生、考试和九科成绩
- 学生信息增加、删除、修改和查询
- 某学生某场考试九科成绩增加、删除和修改
- 按学号、姓名、班级、考试查询
- 按总分、指定科目、学号、姓名排序
- 总分和单科统计、排名
- 操作成功/失败提示
- 非法输入处理
- 退出前保存数据

### 统计与特色功能

- 总分及九科平均分、最高分、最低分、及格率、分数段
- 单科得分率、学科强弱项分析
- 个人多场考试趋势
- 按考试配置九科满分
- 缺考和不考科目处理
- 导出趋势折线图和九科雷达图
- 图表使用 HTML + SVG，无第三方依赖

## 4. 技术规范

- 语言标准：C++17
- 核心数据组织：手写单链表
- 数据持久化：手写文本文件读写
- 开发工具：Visual Studio Code + C/C++ Extension Pack
- 编译器：MinGW-w64 GCC
- 数据编码：UTF-8

允许使用 `std::function` 传递链表排序比较回调，排序算法使用手写指针重排。其他允许的标准库工具包括 `std::string`、`std::cout`、`std::cin`、`std::fstream`、`std::getline`、`std::ostringstream`、`std::iomanip`、`std::cmath`。

禁止使用：`std::list`、`std::forward_list`、`vector`、`deque`、`array`、`map`、`set`、`unordered_*`、`std::sort`、第三方 JSON/CSV/绘图库。

核心链表操作、排序和文件读写必须由小组自己实现。

## 5. 目标目录结构

```text
C-final-project/
├── README.md
├── include/
│   ├── model.h
│   ├── list.h
│   ├── fileio.h
│   ├── service.h
│   ├── chart.h
│   └── ui.h
├── src/
│   ├── list.cpp
│   ├── fileio.cpp
│   ├── service_query.cpp
│   ├── service_stat.cpp
│   ├── chart.cpp
│   ├── ui_input.cpp
│   ├── ui_menu.cpp
│   └── main.cpp
├── data/
│   ├── students.txt
│   ├── exams.txt
│   └── scores.txt
└── docs/
    ├── data-format.md
    ├── module-design.md
    └── test-cases.md
```

## 6. 编译与运行

以下命令已在当前 M2 源码上完成构建。考试管理、排序、排名和统计菜单当前显示待实现，后续继续补齐。

### 配置 GCC

如果 `g++` 不在 PATH 中，在 PowerShell 中执行：

```powershell
$env:Path = "C:\msys64-codex\ucrt64\bin;" + $env:Path
g++ --version
```

### 编译

在项目根目录执行：

```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude `
    src/list.cpp `
    src/fileio.cpp `
    src/service_query.cpp `
    src/service_stat.cpp `
    src/ui_input.cpp `
    src/ui_menu.cpp `
    src/main.cpp `
    -o score.exe
```

### 运行

```powershell
.\score.exe
```

运行时输入包含 `students.txt`、`exams.txt`、`scores.txt` 的数据目录；直接回车使用 `data/`。若加载跳过了记录，退出时需要输入 `YES` 才会保存。图表导出后用浏览器打开生成的 `.html` 文件。

## 7. 数据文件格式与样例

B 已提交 `data/` 中的正常样例和 `tests/invalid/` 中的异常样例。正常样例包含 3 场考试、6 名学生、13 条成绩；异常样例覆盖重复编号、无效引用、分数越界等情况。

程序从所选目录的以下文件读取数据：

- `students.txt`：`学号|姓名|班级`
- `exams.txt`：`考试编号|考试名称|日期|九科满分`
- `scores.txt`：`学号|考试编号|语文|数学|英语|物理|化学|政治|历史|地理|生物`

九科顺序固定为：语文、数学、英语、物理、化学、政治、历史、地理、生物。

`-` 表示缺考或该场不考该科；`0` 是有效成绩。字段和校验规则见 [B-数据格式与校验规范](docs/B-数据格式与校验规范.md)。可运行 `powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\check-fixtures.ps1` 检查样例；它检查的是数据文件，不代表 C++ 文件模块已完成联调。

## 8. 小组成员与分工

| 姓名 | 学号 | 角色 | 负责模块 |
|---|---|---|---|
| 韦林琪 | 26123347 | A（组长） | 架构、数据模型、手写单链表、程序入口、安全输入、代码集成与发布 |
| 刘宇晨 | 26123346 | B | 文件读写、三份数据格式、字段校验、样例数据、编译运行说明 |
| 张梓玥 | 26123341 | C | 查询、增删改、手写排序、排名、菜单、输入交互和测试用例 |
| 吴宇萱 | 26123339 | D | 总分与单科统计、趋势分析、强弱项、HTML/SVG 图表、调试记录 |

参考模块：

- 架构与数据层：数据模型、手写单链表、程序入口、代码集成
- 文件层：文件加载与保存、字段校验、样例数据、编译说明
- 业务层：查询、增删改、排序、排名、菜单和输入校验
- 统计层：总分与单科统计、趋势、强弱项、HTML/SVG 图表

## 9. Git 协作规范

分支建议：

```text
feature/a-list-main
feature/b-fileio
feature/c-query-ui
feature/d-stat-chart
```

要求：

- 每位成员使用自己的 Git 账号提交。
- 每人至少完成 6 次有意义提交。
- 提交分布在至少 3 个不同日期。
- 提交信息说明“做了什么、为什么修改”。

示例：

```text
feat(list): 增加学生结点尾部插入函数
fix(list): 修复删除尾节点后尾指针未更新
feat(fileio): 增加九科成绩读取与校验
test(query): 增加无结果查询和非法输入测试
```

## 10. 阶段里程碑

| 阶段 | 主要目标 | tag |
|---|---|---|
| M1 | 场景、数据格式、模块图、接口、样例数据 | `M1` |
| M2 | 单链表、文件加载保存、基础查询、增删改、排序和统计 | `M2` |
| M3 | 全部功能、测试、调试记录、报告和最终交付 | `M3` |

## 11. 交付信息

- 仓库链接：https://github.com/weilinqi/C-final-project
- 最终 commit hash：待填写
- 最终 tag：待填写
- 设计报告 PDF：待填写
- 可执行程序：`score.exe`
- 样例数据目录：`data/`；异常样例：`tests/invalid/`

