# D 模块 M1：HTML/SVG 图表输出规格

> 提交人：吴宇萱（D，学号 26123339）  
> 阶段：M1 设计冻结，不要求功能实现完成  
> 关联文件：`include/chart.h`、`src/chart.cpp`（M1 只定稿接口与输出规格，不写实现）  
> 依据：`AI开发说明-学生成绩管理系统.md` 第 3.7 节、`成绩管理系统-M1分工与第一阶段计划.md` 第五部分

## 1. 已确认的身份与边界

- 我是吴宇萱，角色 D，负责 HTML/SVG 图表导出。
- 可修改文件仅限：`include/service_stat.h`、`src/service_stat.cpp`、`include/chart.h`、`src/chart.cpp`。
- 本次只定稿图表输出规格，不修改他人文件，不新增公共接口。
- 使用冻结接口：`chart::exportTrendHtml`、`chart::exportRadarHtml`；输入类型 `TrendPoint`、`SubjectRate` 来自 `service_stat.h`。
- 图表模块只接收统计结果数组，不重新遍历链表、不读写数据文件、不调用 `query::*` 或 `stats::*`。

## 2. 总体输出约定

| 项目 | 规格 |
|---|---|
| 文件类型 | 单个 `.html` 文件，内含手写 SVG 元素，不引用外部图片、JS 或 CSS 库 |
| 字符编码 | UTF-8 |
| 中文字体 | `font-family="Microsoft YaHei, SimHei, sans-serif"` |
| 标题 | `exportTrendHtml` 用参数 `title`；`exportRadarHtml` 用参数 `title`，并在副标题显示 `studentName` |
| 文本转义 | 所有来自参数的字符串（标题、学生姓名、考试编号）写入 HTML/SVG 前必须转义 `&`、`<`、`>`、`"`、`'` |
| 失败处理 | 文件打不开、写入失败、`count <= 0` 或数组为 `nullptr` 时返回 `false`，不生成半截有效文件 |
| 空数据 | 生成提示“暂无可显示的统计数据”的 HTML 页面并返回 `true`（若调用方仍选择生成；实现约定：count <= 0 返回 false，不生成文件） |
| 输出目录 | 由调用方通过 `filePath` 指定；C 的菜单负责拼接文件名，D 不自行创建目录 |

## 3. 折线图：`chart::exportTrendHtml`

### 3.1 输入

- `points[]`：按考试顺序排列的 `TrendPoint`。
- `count`：点数；`count > 0` 且 `points != nullptr`。
- 使用字段：`examId`、`averageScore`、`rate`、`rank`。

### 3.2 画布规格

- SVG 画布：`viewBox="0 0 900 480"`。
- 绘图区：`left=80, top=60, right=850, rightBottom=420`（宽 770，高 360）。
- 标题居中：`x=450, y=32`，字号 20。
- 坐标说明：横轴为考试序号/编号，纵轴为分数或得分率，由曲线上标注值说明单位。

### 3.3 坐标映射

- X 轴：n 个点时，第 i 个点的 x = `80 + i × 770 / (n-1)`（n=1 时居中 `x=465`）。
- Y 轴：纵轴上限取 `max(所有 averageScore) × 1.1`，若最大值为 0 取 1；最小 0。
- Y 映射：`y = 420 - (averageScore / yMax) × 360`。
- 网格线：0%、25%、50%、75%、100% 共 5 条水平线，标注对应分数 `yMax × 比例`，保留 1 位小数。
- 折线：用 `<polyline>` 连接各点，线条颜色 `#2b7fff`，宽度 2.5。
- 数据点：用 `<circle>` 半径 4，颜色 `#2b7fff`。
- 每个点上方标注：`averageScore`（1 位小数）和得分率 `rate × 100%`（1 位小数）；`rank > 0` 时附加 `第N名`。

### 3.4 HTML 结构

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
  <!-- 坐标轴、网格、折线、点、标注 -->
</svg>
<p>说明：本图由学生成绩管理系统导出，横轴为考试，纵轴为分数或得分率。</p>
</body>
</html>
```

## 4. 雷达图：`chart::exportRadarHtml`

### 4.1 输入

- `rates[]`：9 个 `SubjectRate`，顺序必须按 `SubjectIndex` 0~8，与 `SUBJECT_NAMES` 对齐。
- `count`：应为 9；不足 9 时按传入顺序绘制前 count 个；`count > 9` 按 9 处理。
- 使用字段：`subject`、`rate`。

### 4.2 画布规格

- SVG 画布：`viewBox="0 0 800 620"`。
- 圆心：`(400, 300)`；最大半径 `R = 210`。
- 标题区域：`x=400, y=32`；副标题显示学生姓名 `studentName`。
- 网格：5 层正九边形，半径比例 0.2/0.4/0.6/0.8/1.0，颜色 `#d0d7e5`。
- 轴线：9 条从圆心到外框顶点的射线，颜色 `#d0d7e5`。
- 顶点角度：第 i 科顶点角度 `θ_i = -90° + i × 40°`，第 i 科数据点半径 = `R × clamp(rate, 0, 1)`。
- 数据多边形：`<polygon>` 填充 `rgba(43,127,255,0.25)`、描边 `#2b7fff`、宽 2.5。
- 科目标签：外框顶点外侧 28px，使用 `SUBJECT_NAMES[subject]`（由 D 在 chart.cpp 内按固定九科顺序内置名称数组，不依赖其他模块头文件）。
- 数值标注：每个数据点旁标注 `rate × 100%`（1 位小数）。

### 4.3 HTML 结构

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
<p>说明：雷达图按九科得分率绘制，缺考或不计入科目得分率为 0。</p>
</body>
</html>
```

## 5. 数值与文本处理

- 所有 `double` 输出保留 1 位小数；`rate` 输出为百分比并保留 1 位小数。
- 所有输入字符串写入 HTML/SVG 前必须转义。
- `clamp(rate, 0, 1)` 防止越界半径；不产生 `nan`。
- 不引用外部 CSS/JS/CDN，浏览器离线打开即可查看。
- 不使用第三方绘图库或 `std::vector`，用 `std::ostringstream` 拼 HTML 字符串。

## 6. 调用约定（与 C 的协作）

- C 在菜单中调用 `stats::calcStudentTrend/calcClassTrend` 得到 `TrendPoint` 数组，再调用 `exportTrendHtml` 导出折线图。
- C 在菜单中调用 `stats::calcSubjectStats` 得到 `SubjectRate` 数组，再调用 `exportRadarHtml` 导出雷达图。
- D 的图表函数不负责弹出菜单、不负责控制台提示、不负责决定文件路径。
- C 需要把导出成功/失败提示写到菜单里，D 只返回 `bool`。

## 7. M1 需要全组确认的问题

1. 折线图纵轴用“得分率”还是“实际分数”？本稿采用实际分数为主轴、标注得分率。
- 本题由 `TrendPoint::averageScore` 主轴 + `rate` 标注兼顾两种需求，若评审要求主轴用得分率需修改本文。
2. 雷达图在缺考科目显示 0，是否认可？本稿按 0 处理并注明。
3. 科目名称数组内置在 `chart.cpp` 匿名命名空间中，是否认可？因冻结接口没有传入名称数组，建议内置固定九科名称。
4. `count <= 0` 返回 `false` 且不生成文件，是否认可？
5. 图表标题和文件名拼接由 C 负责，D 只接收完整路径，是否认可？

> 以上问题未经全组确认前，代码实现不得写死与本文不同的规格；若评审改动，先修改本文并重新确认，再改 `chart.cpp`。
