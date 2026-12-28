# D 模块 M1：HTML/SVG 图表输出规格

> 提交人：吴宇萱（D，学号 26123339）  
> 阶段：M1 设计冻结；M3 实现生效同步（2026-12-25）  
> 关联文件：`include/chart.h`、`src/chart.cpp`、`tests/d-m3.cpp`、`tools/test-d-m3.ps1`  
> 依据：`AI开发说明-学生成绩管理系统.md` 第 3.7 节、`成绩管理系统-M1分工与第一阶段计划.md` 第五部分，以及 A《给 D 的 M1 任务说明》第 3 节

## 0. 本次修订记录（按 A 的 M1 交接任务）

| 序号 | 修订点 | 处理方式 |
|---|---|---|
| 1 | 空数据契约自相矛盾（既写"返回 false"又写"生成提示页返回 true"） | 统一为唯一契约：`count<=0` 或空数组 → 返回 `false`，不生成文件；空数据提示交给 C 的菜单 |
| 5 | M3 实现生效（2026-12-25） | 按本规格实现 `src/chart.cpp` 两个接口；补充全无有效数据返回 `false`、非法科目下标返回 `false`、临时文件+备份的安全写出；考试多时标签抽稀与上下交错 |
| 6 | 双组雷达补齐（2026-12-28） | 按 `docs/M3-公共接口与口径.md` 第 5 节补齐个人与所属班级双组 `exportRadarHtml` 重载，固定九科双系列与图例、按科目下标归一化、完整转义与失败保护 |
| 2 | 趋势图缺考点与有效零分无法区分 | 接入统计文档的 `rank=-1` 哨兵：空心点 + 标注"缺考/无数据" + 折线断开 |
| 3 | 雷达图缺考科目显示 0 易被当成有效零分 | 补图例与标签：无有效成绩的科目单独标注"`无数据`"，与有效零分区分 |
| 4 | 九科名称内置数组可能与 A 的 `SUBJECT_NAMES` 不一致 | 改为直接复用 `SUBJECT_NAMES`（经 `chart.h→service_stat.h→list.h→model.h` 传递包含可见），不内置数组 |

## 1. 已确认的身份与边界

- 我是吴宇萱，角色 D，负责 HTML/SVG 图表导出。
- 可修改文件仅限：`include/service_stat.h`、`src/service_stat.cpp`、`include/chart.h`、`src/chart.cpp`，以及 D 的文档。M1 只建立公共头文件与定稿规格，不写 `.cpp` 实现。
- 本次不修改他人文件，不新增公共接口。
- 使用冻结接口：`chart::exportTrendHtml`、`chart::exportRadarHtml`；输入类型 `TrendPoint`、`SubjectRate` 来自 `service_stat.h`。
- 图表模块只接收统计结果数组，不重新遍历链表、不读写数据文件、不调用 `query::*` 或 `stats::*`。

## 2. 总体输出约定（空数据契约已统一）

| 项目 | 规格 |
|---|---|
| 文件类型 | 单个 `.html` 文件，内含手写 SVG 元素，不引用外部图片、JS 或 CSS 库 |
| 字符编码 | UTF-8 |
| 中文字体 | `font-family="Microsoft YaHei, SimHei, sans-serif"` |
| 标题 | `exportTrendHtml` 用参数 `title`；`exportRadarHtml` 用参数 `title`，并在副标题显示 `studentName` |
| 文本转义 | 所有来自参数的字符串（标题、学生姓名、考试编号）写入 HTML/SVG 前必须转义 `&`、`<`、`>`、`"`、`'` |
| **成功契约** | 成功生成文件返回 `true` |
| **失败契约（唯一）** | 文件打不开、写入失败、`count <= 0`、数组为 `nullptr`、全部为无数据（`rank<0` 或 `validCount==0`）、雷达图出现非法科目下标或非有限数值时一律返回 `false`，不生成文件。`bool` 返回值语义单纯：`true` = 图表文件已成功写出 |
| **安全写出** | 先写 `filePath + ".tmp"` 并确认 flush 成功；目标已存在时先改名备份为 `filePath + ".bak"`，再替换；任一步失败清理临时文件并恢复备份，保护已有有效文件 |
| 空数据提示 | 由 C 的菜单在调用前判断统计点数为 0，直接打印"暂无可显示的统计数据"；chart 不生成空提示页，避免返回值语义分裂 |
| 输出目录 | 由调用方通过 `filePath` 指定；C 的菜单负责拼接文件名，D 不自行创建目录 |

## 3. 折线图：`chart::exportTrendHtml`

### 3.1 输入

- `points[]`：按考试顺序排列的 `TrendPoint`。
- `count`：点数；`count > 0` 且 `points != nullptr` 才生成文件。
- 使用字段：`examId`、`averageScore`、`rate`、`rank`。
- `rank < 0` 的点表示"缺考/无数据"，按 3.4 节渲染为空心点并断线。

### 3.2 画布规格

- SVG 画布：`viewBox="0 0 900 480"`。
- 绘图区：`left=80, top=60, right=850, rightBottom=420`（宽 770，高 360）。
- 标题居中：`x=450, y=32`，字号 20。
- 坐标说明：横轴为考试序号/编号，纵轴为分数或得分率，由曲线上标注值说明单位。

### 3.3 坐标映射

- X 轴：n 个点时，第 i 个点的 x = `80 + i × 770 / (n-1)`（n=1 时居中 `x=465`）。
- Y 轴：纵轴上限取 `max(所有有效点 averageScore) × 1.1`，若最大值为 0 取 1；最小 0。`rank<0` 的占位点不参与 yMax 计算。
- Y 映射：`y = 420 - (averageScore / yMax) × 360`。
- 网格线：0%、25%、50%、75%、100% 共 5 条水平线，标注对应分数 `yMax × 比例`，保留 1 位小数。
- 折线：只对连续的有效点（`rank >= 0`）用 `<polyline>` 连接，颜色 `#2b7fff`，宽度 2.5；遇到 `rank < 0` 的点断开，不把缺考当 0 分连成下降线。单个有效点不画折线，只画实心点。
- 标签可读性：考试数 > 8 时横轴编号按等间隔抽稀显示（末场必显示）；考试数 > 6 时数据标注按奇偶上下交错，避免重叠。
- 数据点：有效点用 `<circle>` 半径 4、颜色 `#2b7fff`；`rank < 0` 的点画空心圈（填充白、描边 `#2b7fff`），旁注"缺考/无数据"。

### 3.4 标注规则

- 有效点上方标注：`averageScore`（1 位小数）和得分率 `rate × 100%`（1 位小数）；`rank > 0` 时附加 `第N名`，`rank == 0` 时标注"无排名"。
- 无数据点（`rank < 0`）：标注"缺考/无数据"，不显示 0 分数值，避免误读为有效零分。

### 3.5 HTML 结构

```html
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<title>{title}</title>
</head>
<body>
<h2>{title}</h2>
<svg viewBox="0 0 900 480" xmlns="http://www.w3.org/2000/svg">
  <!-- 坐标轴、网格、折线（有效点连续段）、实心/空心点、标注 -->
</svg>
<p>说明：本图由学生成绩管理系统导出，横轴为考试，纵轴为分数或得分率。空心点表示该场缺考或无数据，不计入折线。</p>
</body>
</html>
```

## 4. 雷达图：`chart::exportRadarHtml`

### 4.1 输入

- `rates[]`：`SubjectRate` 数组，顺序按 `SubjectIndex` 0~8 与 `SUBJECT_NAMES` 对齐。
- `count`：应为 9；不足 9 时按传入顺序绘制前 count 个；`count > 9` 按 9 处理；`count <= 0` 或数组为空返回 `false`。
- 使用字段：`subject`、`rate`、`validCount`。

### 4.2 画布规格

- SVG 画布：`viewBox="0 0 800 620"`。
- 圆心：`(400, 300)`；最大半径 `R = 210`。
- 标题区域：`x=400, y=32`；副标题显示学生姓名 `studentName`。
- 网格：5 层正九边形，半径比例 0.2/0.4/0.6/0.8/1.0，颜色 `#d0d7e5`。
- 轴线：9 条从圆心到外框顶点的射线，颜色 `#d0d7e5`。
- 顶点角度：第 i 科顶点角度 `θ_i = -90° + i × 40°`，第 i 科数据点半径 = `R × clamp(rate, 0, 1)`。
- 数据多边形：`<polygon>` 填充 `rgba(43,127,255,0.25)`、描边 `#2b7fff`、宽 2.5。
- 科目标签：外框顶点外侧 28px，使用 `SUBJECT_NAMES[subject]`。
- 数值标注：每个数据点旁标注 `rate × 100%`（1 位小数）。

### 4.3 九科名称与缺考图例

- **名称来源：** 直接复用 A 的 `SUBJECT_NAMES`，不内置名称数组。`chart.h → service_stat.h → list.h → model.h` 传递包含使 `SUBJECT_NAMES` 可见，无需新增 include，符合总说明第 3.10 节对 `chart.cpp` 的头文件限制，也保证与全组九科顺序始终一致。
- **缺考/不考区分：** `validCount == 0` 的科目视为"无有效成绩"，其 `rate` 即使为 0 也不代表有效零分。渲染时该科标签加注"（无数据）"，数值标注写"无数据"而非"0.0%"，数据点画空心。
- **图例：** 图表下方加一行说明——"实心点为有效成绩；空心并标注'无数据'的科目表示该场缺考或不考，不是 0 分。"
- 这样既避免"缺考被当成有效零分"，又不新增公共接口，只读取 `SubjectRate` 现有字段。

### 4.4 HTML 结构

```html
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<title>{title}</title>
</head>
<body>
<h2>{title}</h2>
<p>学生：{studentName}</p>
<svg viewBox="0 0 800 620" xmlns="http://www.w3.org/2000/svg">
  <!-- 九边形网格、轴线、数据多边形、标签 -->
</svg>
<p>说明：雷达图按九科得分率绘制。空心并标注"无数据"的科目表示该场缺考或不考，不是 0 分。</p>
</body>
</html>
```

## 4A. 双组雷达图：`chart::exportRadarHtml`（个人 vs 所属班级）

依据 `docs/M3-公共接口与口径.md` 第 5 节，2026-12-28 已同步声明与实现：

```cpp
bool exportRadarHtml(const std::string& filePath,
                     const std::string& title,
                     const std::string& studentName,
                     const SubjectRate studentRates[],
                     const std::string& className,
                     const SubjectRate classRates[], int count);
```

- **固定九轴：** 始终按 `SUBJECT_NAMES` 画九科，两组输入按各自元素的 `subject` 下标归一化到对应轴；某元素 `subject` 越界或同组重复、传入非有限数值均返回 `false`。`count > 9` 只取前 9 项，`count <= 0` 或任一数组为空返回 `false`。
- **双系列与图例：** 个人为蓝色实线 `#2b7fff`、填充 `rgba(43,127,255,0.20)`；班级为橙色虚线 `#f59e0b`、填充 `rgba(245,158,11,0.18)`。图例分别显示 `个人：{studentName}` 与 `班级：{className}`，画布 `viewBox="0 0 800 660"`，圆心 `(400, 330)`、半径 `195`。
- **无数据与零分：** `validCount == 0` 的系列在该轴画空心圆并标"无数据"；仅当两组在同一轴都无数据时，科目标签加注"（无数据）"；有效零分照常按半径 0 画实心点并标 `0.0%`。个人与班级的百分比标注分别位于点的上方与下方，避免重叠。
- **失败契约：** 两组都无有效科目、非法数值、空指针、非正数量或文件写入失败返回 `false`，不生成或覆盖已有文件；成功时先写 `.tmp`，再以 `.bak` 备份替换目标，确认关闭与替换成功后返回 `true`。
- **文本转义：** `title`、`studentName`、`className` 与九科名称均经 `escapeHtml` 转义 `& < > " '`，输出 UTF-8 离线 HTML/SVG。

## 5. 数值与文本处理

- 所有 `double` 输出保留 1 位小数；`rate` 输出为百分比并保留 1 位小数。
- 所有输入字符串写入 HTML/SVG 前必须转义 `&`、`<`、`>`、`"`、`'`，防止破坏标签结构。
- `clamp(rate, 0, 1)` 防止越界半径；不产生 `nan`。
- 不引用外部 CSS/JS/CDN，浏览器离线打开即可查看。
- 不使用第三方绘图库或 `std::vector`，用 `std::ostringstream` 拼 HTML 字符串。
- 保留规则：强弱阈值 90% 强/60% 弱、排名从 1 起、所有除法先判分母 > 0、HTML 文本转义——这些规则在统计文档与本文保持一致，不因本次修订改动。

## 6. 调用约定（与 C 的协作）

- C 在菜单中调用 `stats::calcStudentTrend/calcClassTrend` 得到 `TrendPoint` 数组；若返回点数为 0，C 直接打印"暂无可显示的统计数据"，不调用 chart；否则调用 `exportTrendHtml` 导出折线图。
- C 在菜单中调用 `stats::calcSubjectStats` 得到 `SubjectRate` 数组；若返回科目数为 0，C 打印提示；否则调用单组 `exportRadarHtml(filePath, title, studentName, rates, count)` 导出雷达图。
- 个人与班级对比时，C 用同一考试分别调用 `stats::calcStudentSubjectRates` 与 `stats::calcClassSubjectRates` 得到两组 `SubjectRate[9]`，两者均返回 9 后调用双组重载：
  `chart::exportRadarHtml(filePath, title, studentName, studentRates, className, classRates, 9)`；按返回 `bool` 提示成功与实际路径。
- D 的图表函数不负责弹出菜单、不负责控制台提示、不负责决定文件路径；C 负责把导出成功/失败提示写到菜单里，D 只返回 `bool`。

## 7. 待全组确认的问题（建议 / 理由 / 状态）

| 编号 | 问题 | D 的建议 | 理由 | 状态 |
|---|---|---|---|---|
| 1 | 折线图纵轴单位 | `averageScore` 为主轴、`rate` 标注 | 兼顾分数与得分率两种需求 | 待确认 |
| 2 | 缺考点渲染 | `rank=-1` → 空心点、标注、断线 | 与统计文档哨兵约定一致，不新增接口 | 待确认（依赖统计文档问题 3） |
| 3 | 雷达图缺考科目 | `validCount==0` → 空心、标"无数据"、图例说明 | 避免误读为有效零分 | 待确认 |
| 4 | 九科名称来源 | 复用 `SUBJECT_NAMES` | 经传递包含可见，无需新增 include，与全组顺序一致 | 待确认 |
| 5 | 空数据契约 | `count<=0` → 返回 `false` 不生成文件；提示交给 C | 消除文档内部矛盾，`bool` 语义单纯 | 待确认 |
| 6 | 文件路径职责 | C 拼完整路径，D 只接收 `filePath` | 冻结接口已固定 | 待确认 |

> 以上问题经全组确认前，代码实现不得写死与本文不同的规格；若评审改动，先修改本文并重新确认，再改 `chart.cpp`。

### M3 实现状态（2026-12-25）

- `src/chart.cpp` 已按本文实现 `exportTrendHtml` 与单组 `exportRadarHtml`；测试源码 `tests/d-m3.cpp` 与脚本 `tools/test-d-m3.ps1` 覆盖空数组、全无数据、单点/全零、断线、稀疏缺科、特殊文本、不可写路径与已有文件覆盖。
- 2026-12-28：按 `docs/M3-公共接口与口径.md` 第 5 节补齐双组 `exportRadarHtml` 重载（`include/chart.h`、`src/chart.cpp`），`tests/d-m3.cpp` 同步扩充非法参数、转义、零分、无数据系列与覆盖已有文件断言，总计 187 项检查（其中新增 57 项）。
