# C 模块 M3 开发记录（张梓玥 · 学号 26123341）

> 记录范围：M3 阶段 C 的实际改动、真实问题、修复与回归。上一阶段记录见 `C-M2开发记录.md`（保留为历史）。
> 记录时间：2026-12-27　环境：`Apple clang version 21.0.0`，`arm64-apple-darwin25.6.0`（Windows 为 MinGW GCC，命令一致）

---

## 1. 本轮交付

| 类别 | 内容 |
|---|---|
| 代码 | `src/ui_menu.cpp`：新增 `--- 分析与图表 ---` 子菜单（6 项 + 返回），`handleMenuChoice` 的 `case 8` 接入真实实现；顺手清掉历史警告 |
| 辅助函数（匿名命名空间，不对外） | `readTrendSubject`、`newTrendBuffer`、`printTrendPoints`、`rateStatusText`、`printSubjectStatus`、`resetSubjectStatus`、`collectStudentSubjectStatus`、`collectClassSubjectStatus`、`exportRadarFor`、`menuAnalysis` |
| 测试 | `tests/c-m2/c-menu.cpp` 新增 `verifyAnalysisMenu`（44 项，断言前缀 `分析菜单：`），菜单测试 109 → **153** 项；`main` 改为可接收导出目录 |
| 脚本 | `tools/test-c-m2.ps1` 把 `build\c-m2-tests` 作为参数传给菜单测试，导出的 HTML 落在 build 目录 |
| 文档 | `C-testcases.md` 新增第十一节（C-103 ~ C-113）；`C-菜单及函数清单、正误输入提示.md` 更新菜单 8 状态与提示文案；`C-M2测试执行记录.md` 计数更新到 531 |

主线菜单 8 各项的调用关系：

| 子菜单 | 调用 | 状态 |
|---|---|---|
| 8.1 个人成绩趋势 | `stats::calcStudentTrend`（`subject = ALL_SUBJECTS` 为总分，`0~8` 为单科） | ✅ |
| 8.2 班级成绩趋势 | `stats::calcClassTrend` | ✅ |
| 8.3 学科强弱项 · 全体 | `stats::calcSubjectStats` + `stats::findWeakSubjects`（阈值 0.6） | ✅ |
| 8.3 · 班级 / 个人 | `stats::calcClassSubjectRates` / `calcStudentSubjectRates` | ✅（D 交付后由桥接改为直接调用） |
| 8.4 进步与退步榜 | `stats::rankProgress`（D 直接打印整张表） | ✅ |
| 8.5 导出趋势图 | `chart::exportTrendHtml` | ✅ |
| 8.6 导出雷达图 · 个人 / 班级 | `chart::exportRadarHtml`（单组重载） | ✅ |
| 8.6 · 个人与班级对比 | `chart::exportRadarHtml` 双组重载 | ✅（D 已交付，`exportCompareRadar` 接入） |

---

## 2. 真实问题与修复

### 2.1 历史警告：`unused parameter 'exams'`

```text
src/ui_menu.cpp:234:32: warning: unused parameter 'exams' [-Wunused-parameter]
  234 |     void menuStudent(ExamList& exams, StudentList& students)
```

- **原因**：`menuStudent` 只操作学生，不需要 `exams`，但为了和其它子菜单保持统一签名没有去掉参数。
- **修复**：函数体首行加 `(void)exams;`。
- **回归**：`g++ -std=c++17 -Wall -Wextra -Wpedantic` 编译 `list/fileio/service_query/service_stat/chart/ui_input/ui_menu/main` **零警告**；菜单测试全过（当时 149 项，补 C-113 后为 153 项）。

### 2.2 菜单 8 原来是占位输出

- **现象**：`handleMenuChoice` 的 `case 8` 只打印 `分析与图表将在 M3 实现。`。
- **原因**：M2 阶段 D 的统计与图表接口未到齐，先留了阶段提示。
- **修复**：新增 `menuAnalysis`（`const ExamList&, const StudentList&`，只读分析与导出），`case 8` 改为调用它；6 个子功能按 `docs/M3-公共接口与口径.md` 第 4、5 节接入。
- **回归**：`分析菜单：菜单 8 可进入`、`分析菜单：六个特色功能全部列出`，以及 C-103 ~ C-112 全部通过。

### 2.3 主菜单可达性测试因菜单 8 变成子菜单而失败（回归中发现的真实问题）

```text
FAIL: 菜单：脚本输入正常结束
FAIL: 菜单：选项 8 显示 M3 阶段提示
```

- **原因**：`verifyMenuReachability` 的脚本是 `8\n` 直接回主菜单（旧行为是打印一行提示），现在 8 会进入子菜单再读一个选项，脚本提前用尽 → `InputEnded`；断言也还写着旧文案。
- **修复**：脚本改成 `8\n0\n`（进入子菜单再按 0 返回），断言改为 `菜单：选项 8 进入分析与图表子菜单`。
- **回归**：`C 菜单 checks 149, failures 0`（当时计数；D 交付并补对比雷达用例后为 153 项）。

### 2.4 班级趋势图「对象一致」断言失败

```text
FAIL: 分析菜单：班级趋势图对象一致
```

- **原因**：断言检查导出文件里是否有 `计科2301`，但图表标题当时写的是 `C 班级趋势图`，文件里只有考试编号与标题，不含班级名。
- **修复**：测试用例把标题写成 `计科2301 数学趋势`（真实使用中标题本来就该说明对象），断言同时检查标题与对象。
- **回归**：`分析菜单：班级趋势图对象一致` 通过，导出的 `c-menu-trend-class.html` 含 `计科2301 数学趋势`。

### 2.5 无数据不能被当成 0 分（口径对齐 D）

- **现象/风险**：个人趋势与雷达的九科数据若用「没有记录就填 0」，缺考会被画成有效零分。
- **处理**：桥接只接受 `TrendPoint.rank != -1` 的点，`validCount` 置 0 表示无数据；`printSubjectStatus` 对 `validCount <= 0` 打印 `无数据` 而不是 `0%`。
- **回归**：`分析菜单：缺考科目显示无数据`、`分析菜单：不考科目显示无数据而非 0 分`（20230104 的英语缺考、物理化学不考都显示无数据）。

### 2.6 临时桥接的引入与撤除（历史已修复）

- **引入**：D 未交付 `calcStudentSubjectRates` / `calcClassSubjectRates` 期间，C 侧用 D 已交付的 `calcStudentTrend` / `calcClassTrend` 逐科取回某场九科结果（`collectStudentSubjectStatus` / `collectClassSubjectStatus` + `resetSubjectStatus`），只填展示与雷达图用到的字段，并在注释与文档里标注「D 交付后替换」。
- **撤除**：D 交付（提交 `1d4e77e D-M3修改版`，含两个新函数与双组 `exportRadarHtml` 重载）后，C 删掉这三个桥接函数，8.3 班级/个人改为直接调 `stats::calcClassSubjectRates` / `stats::calcStudentSubjectRates`，8.6 三种雷达图改为 `chart::exportRadarHtml` 的单组/双组重载（新增 `exportCompareRadar`，用 `students.find(studentId)->className` 取所属班级，两组数据必须同场）。
- **一致性验证**：桥接版与直接调用版的输出数值完全一致（例：`E01 计科2301 语文 有效人数=3 平均=89.3333 满分=150 得分率=59.5556% 状态=弱项`），说明桥接只是取数路径不同，口径没偏。
- **回归**：`C 菜单 checks 153, failures 0`（新增 4 项对比雷达断言），完整编译零警告。

---

## 3. 回归结果（本轮真实执行）

| 检查 | 结果 |
|---|---|
| 完整编译（`list/fileio/service_query/service_stat/chart/ui_input/ui_menu/main`） | 成功，**零警告** |
| `tests/c-m2/c-m2.cpp` | `C M2 checks 318, failures 0` |
| `tests/c-m2/c-menu.cpp <导出目录>` | `C 菜单 checks 153, failures 0` |
| `tests/c-m2/c-integration.cpp <数据目录>` | `C 集成 checks 60, failures 0` |
| `tests/a-m2.cpp`（A 的回归） | `A M2 checks 85, failures 0` |
| `tests/d-m3.cpp` / `tests/d-m2.cpp` | `130 / 9`、`119 / 2` —— **D 侧期望过期**（用未改动的 D 源文件跑同样失败，与 C 无关，需 D 更新） |

真实可执行文件的手工菜单回归（`data/` 副本，即 `data/exams.txt` 的 E01/E02/E03 + 6 名学生）：

```text
--- 分析与图表 ---
1. 个人成绩趋势  2. 班级成绩趋势  3. 学科强弱项  4. 进步与退步榜  5. 导出趋势图  6. 导出雷达图  0. 返回上级
```

- 8.1 个人总分：`E01 899 第 2 名`、`E02 752 第 2 名`、`E03 750.75 第 2 名`（按日期升序）
- 8.2 班级数学：`E01 94`、`E02 126`、`E03 83.3333`，名次列 `无排名`
- 8.3 全体 E01：九科状态均为 `普通`，`弱项（得分率<60%）共 0 科`
- 8.4 进步榜：`20230102 李四 计科2301 4 3 1 前进`，`汇总：前进 1 人，后退 0 人，持平 2 人。`
- 8.5 导出：`✅ 趋势图已导出：out/trend-20230101.html（3 个考试数据点，可直接用浏览器离线打开）`
- 8.6 导出：`✅ 雷达图已导出：out/radar-20230101.html（E01，20230101，可用浏览器离线打开）`

测试里导出的 4 个 HTML（`c-menu-trend.html`、`c-menu-trend-class.html`、`c-menu-radar.html`、`c-menu-radar-class.html`）均已断言含 `<svg` 与标题文本。

---

## 4. 未解决与依赖

| 项 | 状态 | 说明 |
|---|---|---|
| `stats::calcStudentSubjectRates`、`stats::calcClassSubjectRates` | ✅ 已交付并接入 | 桥接已删除，8.3 班级/个人与 8.6 单组雷达直接调用 |
| 双组 `chart::exportRadarHtml` 重载 | ✅ 已交付并接入 | 8.6「个人与所属班级同场对比」已实现，C-113 通过 |
| `tests/d-m2.cpp`(2 项) / `tests/d-m3.cpp`(9 项) 期望过期 | 等 D | D 的 fixture 与断言不一致（例：T1 九科都写了 0 分却断言「无人有成绩」） |
| 浏览器打开导出 HTML 的截图留证 | 待做 | 趋势图/雷达图各 1~2 张，随报告素材提交 |
| 报告素材、个人视频、最终 tag | 待做 | 报告素材见 `C-M3报告素材与讲解提纲.md`；视频由本人录制 |

---

## 5. 本次提交与交接

| 项 | 内容 |
|---|---|
| 本人 M2 commit | `b7c56cf`（`M2`，2026-12-27） |
| 本人 M3 commit | 待填写（提交后把 `git log --oneline -1` 的 hash 填到本行） |
| 一键测试命令 | `powershell -ExecutionPolicy Bypass -File tools\test-c-m2.ps1` |
| 实际结果 | `C M2 318` / `C 菜单 153` / `C 集成 60` = **531 项 0 失败**；完整编译零警告 |
| 图表证据 | 测试导出 5 个 HTML：`c-menu-trend.html`、`c-menu-trend-class.html`、`c-menu-radar.html`、`c-menu-radar-class.html`、`c-menu-radar-compare.html`（均断言含 `<svg` 与对象/标题文本） |
| 仍需协作 | ① D 更新 `tests/d-m2.cpp`(2 项) / `tests/d-m3.cpp`(9 项) 过期期望；② 浏览器截图与个人视频由本人补；③ A 汇总报告与最终 tag |
