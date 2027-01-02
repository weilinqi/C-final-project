# D 模块 M3：统计与图表实现、验证与交接记录

> 提交人：吴宇萱（D，学号 26123339）  
> 阶段：M3 统计扩展、特色分析、HTML/SVG 图表与可重复验证（2026-12-25）；个人/班级九科接口与双组雷达补齐（2026-12-28）  
> 依据：`docs/M3-公共接口与口径.md`（A 2026-12-25 采用总计划第 3 节基线）、A《给 D 的 M3 任务说明》（基于 `7565916`）、`docs/D-统计口径说明.md`、`docs/D-图表输出规格.md`、`docs/D-M2-单科字段调整建议.md`、`docs/D-M2-统计验证与调试记录.md`  
> 关联：`include/service_stat.h`、`src/service_stat.cpp`、`include/chart.h`、`src/chart.cpp`、`tests/d-m2.cpp`、`tests/d-m3.cpp`、`tools/test-d-m2.ps1`、`tools/test-d-m3.ps1`、`tests/d-m3-expected.txt`

## 1. 本轮交付与确认来源

| 文件 | 变更 | 来源 / 依据 |
|---|---|---|
| `include/service_stat.h` | `SubjectRate` 末尾追加 `maxScore`、`minScore`、`distribution[5]`；新增 `calcStudentSubjectRates`、`calcClassSubjectRates` 声明；原有字段顺序与含义不变 | `docs/M3-公共接口与口径.md` 第 2、3 节；A M3 说明第 2、3 节 |
| `src/service_stat.cpp` | 扩展 `fillSubjectRate`/`resetExamStats` 为可筛选人群的 `fillSubjectRateFor`；实现 `calcStudentSubjectRates`、`calcClassSubjectRates`、`calcStudentTrend`、`calcClassTrend`、`findWeakSubjects`、`rankProgress`；总分与单科五档、及格线改为两位小数整数交叉比较 | `docs/M3-公共接口与口径.md` 第 2、3、4 节；`D-统计口径说明.md` |
| `include/chart.h` / `src/chart.cpp` | 新建 `src/chart.cpp`，实现 `exportTrendHtml`、单组 `exportRadarHtml` 与个人/班级双组 `exportRadarHtml` 重载 | `docs/M3-公共接口与口径.md` 第 5 节；`D-图表输出规格.md` |
| `tests/d-m3.cpp` | 真实 C++ 验证程序；2026-12-28 版 187 项，2027-01-02 修正输入并新增断言后静态 212 项 | A M3 说明第 7 节；`tests/d-m3-expected.txt` |
| `tools/test-d-m3.ps1` | 编译运行脚本（支持 `-Compiler`） | 复用 `tools/test-d-m2.ps1` 风格 |
| `tests/d-m3-expected.txt` | 手算预期对照与关键指标表 | 与 `tests/d-m3.cpp` 断言一致 |
| D 的口径/图表/字段/接口/验证文档 | 更新为 M3 生效状态并标注确认来源 | A M3 说明第 8 节；`docs/M3-公共接口与口径.md` |

**2026-12-28 补齐完成：** 按 A 的 `docs/M3-公共接口与口径.md` 第 3、5 节原样补齐 `calcStudentSubjectRates`、`calcClassSubjectRates` 与双组 `exportRadarHtml` 重载的声明、实现、C 调用示例与测试。此前"待 A 同步总计划签名"的依赖已消除，C 可直接接入正式菜单。

## 2. 实现口径要点

- **单科扩展指标：** `maxScore`/`minScore` 用首个有效值初始化，含有效零分；`distribution[5]` 按该科得分率五档计数，及格线同为 60%；缺考排除，不考科目保留科目下标且满分/人数/新字段全 0；计入但无人有成绩保留考试满分、`validCount=0`、新字段全 0。
- **精确分界：** `scoreKey = llround(score × 100)`，五档与及格判定用 `scoreKey(score) × 100` 与 `scoreKey(fullScore) × 60/70/80/90` 整数交叉比较，保证 0%、60%、70%、80%、90%、100% 与分界上下两位小数、小数满分下及格人数和分段人数一致。
- **趋势：** 按考试日期升序、同日按编号字典序，使用局部数组不改主链；总分仅成绩完整者有效，单科仅计入且有成绩者有效；有效零分为有效点，无数据 `rank=-1`，单科/班级有效点 `rank=0`，个人总分有效点 `rank` 为两位小数精度同分并列跳号名次。
- **强弱科：** 复用 `calcSubjectStats`，按九科顺序返回 `rate < threshold - 1e-12` 的薄弱科；阈值超出 `[0,1]`（含 NaN）返回 0。
- **进退步榜：** 两场分别按完整人群总分排名（同分并列跳号），取两场均可比学生；进步值 = 前场名次 − 后场名次；按进步值降序、同值学号字典序输出与前进/后退/持平汇总。
- **个人与班级九科结果：** 与 `calcSubjectStats` 共用同一单科填充逻辑，仅限定人群（个人一人、班级同班、全体全部）；个人有效单科 `validCount=1`、平均=最高=最低=本人得分、对应五档人数 1；对象/考试不存在、空数组或非正容量返回 0；对象存在但缺考时仍输出科目元信息与满分，人数为 0。
- **图表：** UTF-8、HTML 内嵌手写 SVG、零外部依赖；完整转义 `& < > " '`；趋势图 `rank<0` 空心点并断线，单组雷达 `validCount==0` 标"无数据"、有效零分标 `0.0%`；双组雷达按 `subject` 下标归一化到固定九轴，蓝实线个人 + 橙虚线班级与图例，某系列无数据画空心点并标"无数据"，仅两组同科均无数据时轴标签加"（无数据）"；复用 `SUBJECT_NAMES`；空指针、非正数量、全无有效数据、非法或重复科目、不可写路径返回 `false`；临时文件 + 备份替换保护已有有效文件。

## 3. 验证证据与执行环境

### 3.1 本次（2026-12-25）静态校验

- `tree-sitter-cpp` 解析 `tests/d-m3.cpp`、`src/chart.cpp`、`src/service_stat.cpp`、`include/service_stat.h`、`include/chart.h`：**全部无 ERROR / missing 节点**。
- Python 独立复算关键断言期望（E01 数学/语文五档、小数满分 100.50 的 12 人分界、单人 72.50 最低分、E01 阈值 0.6/0.65/0.7 薄弱科、E01/E02/E03 总分名次）：**全部与 `tests/d-m3.cpp` 断言一致**。
- 以上为静态解析与手算复算，不是 C++ 真实运行输出。

### 3.2 本人命令、编译器与输出（环境受限）

- 命令（项目根目录，PowerShell）：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-d-m3.ps1
# 或指定编译器：
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-d-m3.ps1 -Compiler 'C:\msys64-codex\ucrt64\bin\g++.exe'
```

- 编译器：无。本机 `PATH` 无 `g++`/`clang++`，项目配置路径 `C:\msys64-codex\ucrt64\bin\g++.exe` 不存在（2026-12-22、12-23、12-25、12-28 四次核对一致）。
- 输出：未产生真实 C++ 运行输出；预期汇总行 `D M3 checks 187, failures 0` 见 `tests/d-m3-expected.txt`。请 A 在 GCC 16.2.0 环境执行后把实际输出、编译器版本补入本节。

### 3.3 本次（2026-12-28）静态校验与独立复算

- `tree-sitter-cpp` 解析 `include/service_stat.h`、`include/chart.h`、`src/service_stat.cpp`、`src/chart.cpp`、`tests/d-m3.cpp`：**全部无 ERROR / missing 节点**。
- AST 精确统计 `tests/d-m3.cpp` 断言调用：原 130 项 + 个人/班级与双组雷达 57 项 = **187 项**。
- Python 按同一口径独立复算新增期望：个人张三语文 118/150 五档 0/0/1/0/0、数学 132/150 五档 0/0/0/1/0、政治 90/100 五档 0/0/0/0/1；赵六语文 100/150 五档 0/1/0/0/0；计科2301 语文 268/3、得分率 268/450、及格 2/3、五档 1/0/1/0/1，数学平均 94、五档 1/0/0/1/1；计科2302 语文平均 109、五档 0/1/1/0/0，数学仅林八 132、五档 0/0/0/1/0；全体/班级/个人语文有效人数 5/3/1 —— **全部与断言一致**。
- 以上为静态解析与手算复算，不是 C++ 真实运行输出。

### 3.4 历史有效证据（保留来源）

- 2026-12-23 A 组长复核：GCC 16.2.0 编译真实 `src/list.cpp`、`src/service_stat.cpp`、`tests/d-m2.cpp`，实际输出 `D M2 checks 119, failures 0`。M3 改动后需重跑该 119 项回归。
- 2026-12-22 A 组长复核：26 项样例与边界检查通过（范围以 A 本地测试源码为准）。

### 3.5 2027-01-02 M3 整合任务本轮核查与改动

**版本**：本地基线 `955e336`（任务书所列 `4381725` 不在本地仓库）；按任务书要求先确认问题在当前版本仍可复现，再修改。

**正式模块修改（D 负责）**
1. `src/chart.cpp` 文件保护：`writeFileSafely` 不再使用固定 `path + ".tmp"` / `path + ".bak"`，改为「时间刻度 + 进程内计数 + 64 次候选探测」生成本轮独占 `.dchart-<stamp>-<n>.tmp/.bak`；只清理本轮创建的文件，绝不删除或覆盖同目录无关占位文件；写入/关闭/替换失败时恢复已有目标。
2. `src/chart.cpp` 中文路径：Windows 下用 `MultiByteToWideChar(CP_UTF8)` 转 UTF-16，统一走 `_wfopen` / `_wremove` / `_wrename`，修复 `中文.html` 显示成功但磁盘文件名乱码；非 Windows 保持字节路径。
3. `src/chart.cpp` 接口边界：`exportTrendHtml` 校验有效点 `rate` 为有限数；单组 `exportRadarHtml` 与双组一致校验重复科目、非法数值与负人数，并按 `subject` 下标归一化到固定九轴，九轴顺序与缺项处理一致。
4. `src/service_stat.cpp` 排序规范：按 README 第 17、98 行禁用 `vector`、`std::stable_sort`、`std::sort`，`orderedExams`、`examTotalRanks`、`rankProgress` 改为调用者提供的原生数组 + 手写稳定插入排序，同日顺序、并列跳号、进退步同值按学号与主链顺序不变。

**两套测试的过时预期与错误输入（先核对测试再改实现）**
- `tests/d-m3.cpp` 共 9 项失败的两处输入原因：
  1. `verifySubjectExt` 在 E01 检查后未重新调用 `calcSubjectStats(..., "E02", ...)`，仍用 `arr` 中的 E01 数据断言 E02 物理/化学不考（1 项失败）。已补 E02 重算并分别断言物理、化学的下标、有效人数、满分、最高最低和五档。
  2. `verifyBoundaries` 的 T1 12 人循环 `makeBlank(sc, hs)` 后误加 `makeFull(hs)`，把九科都标成有成绩，使 8 项「其余八科计入但无人有成绩」断言失败。已改为仅 `hs[0] = true; sc[0] = values[i];`，保留其他完整零分用例，并清理未使用的 `exams` 参数与调用点。
- `tests/d-m2.cpp` 的 `verifyM3Placeholders` 仍按 M3 占位断言返回 0（2 项失败）。已改名为 `verifyM3Behavior` 并换成真实行为断言：个人 20230101 总分趋势 3 点（899/752/750.75，名次均第 2）、班级计科2301 平均（1949/3、704、2190.75/3，`rank=0`）、E01 薄弱科阈值 0.60→0 科 / 0.65→仅语文、E01→E02 进退步输出捕获（20230102 4→3 前进 1，汇总前进 1/后退 0/持平 2）。
- 新增 `verifyChartProtectionAndBoundaries`（20 项断言）：相邻 `.tmp/.bak` 保护、无 `.dchart-` 残留、趋势图 NaN `rate`、单组雷达重复科目与非法数值、失败后旧文件不变、中文/空格路径导出与覆盖。

**本轮静态校验（明确非实测）**
- `tree-sitter-cpp` 解析 6 个源码/头文件：**全部无 ERROR / missing 节点**（过程中发现 `new const ExamNode*[examCap]` 解析歧义，已用 `using ExamPtr = const ExamNode*;` 规避）。
- README 禁用符号扫描：`src/service_stat.cpp`、`src/chart.cpp` **0 命中**。
- AST 断言点数：`tests/d-m2.cpp` 121 → **130**（净 +9）；`tests/d-m3.cpp` 190 → **212**（净 +22）。历史实测 119 / 187 为旧版汇总行，不得当作本轮结果。
- Python 按同一口径复算 M2 新增期望（个人/班级趋势、名次、薄弱科阈值）与 M3 两处修正：**全部与断言一致**。

**本轮执行环境与待补实测**
- 本机 `PATH` 与项目配置路径均无 `g++`/`clang++`，未产生本轮真实 C++ 运行输出；浏览器离线打开与 B 的 `tests/b-m3-data/` 联调同样待完成。
- 复跑命令（项目根目录，GCC 16.2.0）：

```powershell
g++ --version
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-d-m2.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-d-m3.ps1
```

- 通过判定：无 FAIL 行、退出码 0、末行分别为 `D M2 checks 130, failures 0` 与 `D M3 checks 212, failures 0`（以实测数为准）；图表实看 `build/d-m3-tests/out/` 下的 `trend.html`、`radar.html`、`dual-radar.html`、`dual-zero.html`。

## 4. 关键手算对照（摘录，完整见 tests/d-m3-expected.txt）

| 分组 | 场景 | 预期 |
|---|---|---|
| 单科扩展 | E01 数学 | 有效 4、均分 103.5、最高 150、最低 0、得分率 0.69、及格率 0.75、五档 1/0/0/2/1 |
| 单科扩展 | E01 语文 | 有效 5、均分 97.2、最高 150、最低 0、五档 1/1/2/0/1 |
| 边界 | 小数满分 100.50 | 12 人，60%/70%/80%/90% 分界 60.30/70.35/80.40/90.45，五档 3/2/2/2/3，及格 9/12=0.75 |
| 趋势 | 顺序 | 乱序加入后按日期升序、同日编号字典序：E00A、E00B、E01、E02、E03 |
| 趋势 | 20230102 完整零分 | E01 0 分第 4 名、E02 510 第 3 名、E03 540 第 3 名（同分跳号 1/2/2/4） |
| 班级趋势 | 计科2302 | E01 899（仅 1 人完整）；E02 无完整总分 `rank=-1`；E03 无记录 `rank=-1` |
| 强弱科 | E01 阈值 0.6 / 0.65 / 0.7 | 0 科 / 1 科（语文）/ 6 科（语文、数学、英语、物理、政治、历史） |
| 进退步榜 | E01→E02 | 可比 3 人：20230102 +1 前进；20230101、20230103 持平；前进 1/后退 0/持平 2 |
| 图表 | 特殊文本与断线 | `A&B <趋势> "测试" '图'` 完整转义；无数据点断开后仅 1 条折线；稀疏缺科标"无数据"，有效零分标 `0.0%` |

## 5. 真实调试问题记录

1. **C++ 数组 new 表达式解析报错**：初版 `orderedExams` 使用 `new const ExamNode*[n]`，tree-sitter-cpp 在第 146 行报 ERROR 节点。改为 `std::vector<const ExamNode*> + std::stable_sort` 后解析通过，且异常安全、无需手动释放。
2. **测试期望值与手算校准**：编写 `tests/d-m3.cpp` 时，先按直觉写了日期同日辅助场 `E01A/E01B` 与 E03 名次 1，复核发现字典序 `E01 < E01A < E01B`、E03 分数 900/750.75/540 对应名次 1/2/3；另把 100.50 满分 12 人分界档数由 3/2/2/2/1 修正为 3/2/2/2/3、趋势折线段数由 0 修正为 1、雷达图"无数据"断言改为检查"（无数据）"科目标签（避开图例文字）。逐项用 Python 独立复算后全部对齐。
3. **六项与及格分界浮点误差**：为避免 60% 等精确分界受 `double` 误差影响，把及格与五档判定统一改为 `scoreKey` 整数交叉比较（与 M2 的 E01/E02/E03 已验证结果一致）。

## 6. 向 C 交接（当前已生效接口）

### 6.1 完整声明

```cpp
// include/service_stat.h
struct SubjectRate {
    SubjectIndex subject;
    int validCount = 0;
    double averageScore = 0.0;
    double fullScore = 0.0;
    double rate = 0.0;
    double passRate = 0.0;
    double maxScore = 0.0;
    double minScore = 0.0;
    int distribution[5] = {0};
};

namespace stats {
void calcExamStats(const StudentList& students, const ExamList& exams,
                   const std::string& examId, ExamStats& out);
int calcSubjectStats(const StudentList& students, const ExamList& exams,
                     const std::string& examId, SubjectRate out[], int maxOut);
int calcStudentSubjectRates(const StudentList& students, const ExamList& exams,
                            const std::string& studentId, const std::string& examId,
                            SubjectRate out[], int maxOut);
int calcClassSubjectRates(const StudentList& students, const ExamList& exams,
                          const std::string& className, const std::string& examId,
                          SubjectRate out[], int maxOut);
int calcStudentTrend(const StudentList& students, const ExamList& exams,
                     const std::string& studentId, int subject, TrendPoint out[], int maxOut);
int calcClassTrend(const StudentList& students, const ExamList& exams,
                   const std::string& className, int subject, TrendPoint out[], int maxOut);
int findWeakSubjects(const StudentList& students, const ExamList& exams,
                     const std::string& examId, double threshold, SubjectRate out[], int maxOut);
void rankProgress(const StudentList& students, const ExamList& exams,
                  const std::string& firstExamId, const std::string& secondExamId);
}

// include/chart.h
namespace chart {
bool exportTrendHtml(const std::string& filePath, const std::string& title,
                     const TrendPoint points[], int count);
bool exportRadarHtml(const std::string& filePath, const std::string& title,
                     const std::string& studentName, const SubjectRate rates[], int count);
bool exportRadarHtml(const std::string& filePath, const std::string& title,
                     const std::string& studentName, const SubjectRate studentRates[],
                     const std::string& className, const SubjectRate classRates[], int count);
}
```

### 6.2 字段含义、返回数量与边界

| 接口 | 返回数量 / 状态 | 人群与字段 | 边界 |
|---|---|---|---|
| `calcExamStats` | void，填充 `out` | 总分六项与分布用"成绩完整"人群；`subjects[9]` 用各科有效成绩人群，含 `maxScore`/`minScore`/`distribution[5]` | 考试不存在全清零且 `examId` 回填；无完整学生总分全 0 但 `subjects[9]` 照常填 |
| `calcSubjectStats` | `min(maxOut, 9)`；空指针/非正容量/考试不存在返回 0 | 全体各科 `validCount`、`averageScore`、`fullScore`、`rate`、`passRate`、`maxScore`、`minScore`、`distribution[5]`；比例 0~1 | 计入但无成绩保留满分、`validCount=0`、新字段 0；不考科目满分 0、人数 0、新字段 0，仍按九科占位 |
| `calcStudentSubjectRates` | `min(maxOut, 9)`；学生/考试不存在、空数组、非正容量返回 0 | 个人有效单科 `validCount=1`、`averageScore=maxScore=minScore=本人得分`、对应五档人数 1 | 缺考/不考仍输出科目元信息与满分，`validCount=0`、新字段与分布 0 |
| `calcClassSubjectRates` | `min(maxOut, 9)`；班级/考试不存在、空班名、空数组、非正容量返回 0 | 仅统计该班有效成绩，其余字段与全体同义 | 计入但无成绩保留满分、人数 0、新字段 0；不考科目满分 0、人数 0，仍按九科占位 |
| `calcStudentTrend` | 返回考试数（≤`maxOut`）；无效学生/非法科目/空输出/非正容量返回 0 | 按日期升序、同日编号字典序；`examId`/实际得分/当场满分得分率/`rank` | `rank=-1` 无数据；单科有效点 `rank=0`；个人总分有效点 `rank`>0，同分并列跳号 |
| `calcClassTrend` | 同上；班级不存在/非法科目/空输出/非正容量返回 0 | 总分按该班完整人群，单科按该班该科有效成绩 | 有效点 `rank=0`；无有效人群 `rank=-1` |
| `findWeakSubjects` | 薄弱科数（≤`maxOut`）；非法阈值/考试不存在/空输出/非正容量返回 0 | 按九科顺序返回 `rate < threshold` 的 `SubjectRate`；强项由 `rate >= 0.9` 判定 | `threshold` 仅接受 `[0,1]` |
| `rankProgress` | void，控制台输出 | 两场均可排名的完整学生；进步值=前场名次−后场名次 | 同一场/不存在/无可比学生输出提示 |
| `exportTrendHtml` | bool：成功 `true` | 横轴为已排序考试，`rank<0` 空心断线 | 空/全无数据/非法数值/写入失败返回 `false` |
| `exportRadarHtml`（单组） | bool：成功 `true` | 九轴按 `SUBJECT_NAMES`，`validCount==0` 标"无数据"，有效零分标 `0.0%` | 空/全无数据/非法 `subject`/写入失败返回 `false` |
| `exportRadarHtml`（双组重载） | bool：成功 `true` | 固定九轴双系列（个人蓝实线、班级橙虚线）与图例，按 `subject` 下标归一化；某系列无数据画空心点并标"无数据" | 空指针/非正数量/两组全无数据/非法或重复 `subject`/写入失败返回 `false` |

### 6.3 调用示例（C 菜单）

```cpp
// 总分统计菜单
ExamStats examStats;
stats::calcExamStats(students, exams, examId, examStats);
if (examStats.validCount == 0) { /* 提示考试不存在或无完整成绩 */ }
else { /* 显示平均/最高/最低/及格率(%)/五档，以及九科 subjects[i] 的新字段 */ }

// 单科统计菜单（九科指标）
SubjectRate rates[SUBJECT_COUNT];
int n = stats::calcSubjectStats(students, exams, examId, rates, SUBJECT_COUNT);
for (int i = 0; i < n; ++i) {
    if (rates[i].validCount == 0) { /* 显示“无数据”或不考 */ }
    else { /* 显示平均/最高/最低/得分率(%)/及格率(%)/五档人数 */ }
}

// 个人总分趋势与趋势图
TrendPoint points[SUBJECT_COUNT];
int pn = stats::calcStudentTrend(students, exams, studentId, ALL_SUBJECTS, points, SUBJECT_COUNT);
if (pn > 0 && chart::exportTrendHtml(path, title, points, pn)) { /* 提示完整路径 */ }

// 个人九科结果、个人强弱项（阈值 0.6 / 0.9 强项）
SubjectRate studentRates[SUBJECT_COUNT];
int sn = stats::calcStudentSubjectRates(
    students, exams, studentId, examId, studentRates, SUBJECT_COUNT);
for (int i = 0; i < sn; ++i) {
    if (studentRates[i].validCount == 0) { /* 显示“无数据” */ }
    else if (studentRates[i].rate < 0.6) { /* 弱项 */ }
    else if (studentRates[i].rate >= 0.9) { /* 强项 */ }
}

// 所属班级九科结果 + 个人对班级双组雷达（同一场考试）
SubjectRate classRates[SUBJECT_COUNT];
int cn = stats::calcClassSubjectRates(
    students, exams, className, examId, classRates, SUBJECT_COUNT);
if (sn > 0 && cn > 0) {
    bool ok = chart::exportRadarHtml(radarPath, title, studentName,
                                     studentRates, className, classRates, 9);
    /* 按 ok 提示成功与实际路径 */
}

// 全体薄弱科与进退步榜
SubjectRate weak[SUBJECT_COUNT];
int wn = stats::findWeakSubjects(students, exams, examId, 0.6, weak, SUBJECT_COUNT);
stats::rankProgress(students, exams, firstExamId, secondExamId);
```

## 6A. 本人函数清单、调用关系与关键边界（供 A 绘制调用关系图）

**公开函数（`include/service_stat.h` → `src/service_stat.cpp`，`namespace stats`）**
| 函数 | 主要调用关系 | 关键算法与边界 |
|---|---|---|
| `calcExamStats` | `resetExamStats` → `fillSubjectRate` × 9；`totalFullScore`、`isCompleteForExam`、`scoreKey`、`passedByKey`、`rateBucketByKey` | 仅考试不存在时全清零；总分人群为完整成绩者，九科按全体单科口径填充；无除零 |
| `calcSubjectStats` | `fillSubjectRate` × `min(maxOut,9)` | 考试不存在 / 空指针 / 容量≤0 返回 0；计入但无成绩保留满分、`validCount=0` |
| `calcStudentSubjectRates` | `fillSubjectRateFor`（按 `s == student` 筛选） | 返回 `min(maxOut,9)`；个人有效单科人数 1，平均=最高=最低=本人分 |
| `calcClassSubjectRates` | `fillSubjectRateFor`（按 `className` 筛选） | 返回 `min(maxOut,9)`；班级不存在返回 0 |
| `calcStudentTrend` | `orderedExams` → `isCompleteForExam` / `personalTotalRank` / `totalFullScore` | 日期升序同日编号字典序；无数据 `rank=-1`、单科与班级有效点 `rank=0`、个人总分名次两位小数并列跳号 |
| `calcClassTrend` | `orderedExams` → `isCompleteForExam` / `totalFullScore` | 班级总分按完整人群、单科按本科有效人群；主链顺序不变 |
| `findWeakSubjects` | `calcSubjectStats` | 阈值 `[0,1]`（含 NaN 返回 0），`rate < threshold - 1e-12` |
| `rankProgress` | `examTotalRanks` × 2 → `findRank` | 进步值 = 前场名次 − 后场名次；降序、同值学号字典序；手写稳定插入排序 |

**内部辅助（`src/service_stat.cpp` 匿名命名空间）**：`scoreKey`、`totalFullScore`、`isCompleteForExam`、`rateBucketByKey`、`passedByKey`、`resetSubjectRate`、`fillSubjectRateFor`、`fillSubjectRate`、`resetExamStats`、`orderedExams`、`personalTotalRank`、`examTotalRanks`、`findRank`、`ExamPtr`。全部使用原生数组与手写稳定插入排序，不使用 STL 容器与排序算法。

**公开函数（`include/chart.h` → `src/chart.cpp`，`namespace chart`）**
| 函数 | 主要调用关系 | 关键算法与边界 |
|---|---|---|
| `exportTrendHtml` | `escapeHtml`、`fmt1`、`clampValue`、`writeFileSafely` | 有效点 `averageScore`/`rate` 必须有限；`rank<0` 空心断线；`count<=0`、空指针、全无有效数据、写入失败返回 `false` |
| `exportRadarHtml`（单组） | `escapeHtml`、`fmt1`、`clampValue`、`writeFileSafely` | 按 `subject` 归一化到固定九轴；校验重复科目、非法数值、负人数；`validCount==0` 标"无数据" |
| `exportRadarHtml`（双组） | `escapeHtml`、`fmt1`、`clampValue`、`writeFileSafely` | 两组按 `subject` 归一化九轴；蓝实线个人 + 橙虚线班级；两组同科均无数据时轴标签加"（无数据）" |

**图表内部辅助（`src/chart.cpp` 匿名命名空间）**：`escapeHtml`、`clampValue`、`fmt1`、`toNativePath`、`nativeFileExists`、`nativeRemove`、`nativeRename`、`nativeOpenWrite`、`uniqueStamp`、`pickExclusiveNames`、`writeFileSafely`。`writeFileSafely` 使用本轮独占 `.dchart-<stamp>-<n>.tmp/.bak`，Windows 下走 UTF-16 宽字符 API，失败时只清理本轮文件并恢复已有目标。

## 7. 遗留事项与本人提交

- 个人/班级九科结果与双组雷达重载已按 `docs/M3-公共接口与口径.md` 补齐，待 C 在正式菜单接入并做全流程联调。
- 待在 GCC 16.2.0 环境运行 `tools/test-d-m2.ps1`（静态 130 项）与 `tools/test-d-m3.ps1`（静态 212 项），记录实际输出与编译器版本；D 在浏览器检查代表性趋势图、单组与双组雷达的文字、坐标、图例、零分/缺考与离线效果；B 的 `tests/b-m3-data/` 到位后对照 `docs/演示场景索引.md` 复查 E1 完整总分 7 人、五档 2/1/1/1/2、0001 在 E1→E2 从第 5 到第 2、E5 无有效点（当前标为待联调）。
- 全项目正式构建命令需把 `src/chart.cpp` 一并加入（M2 阶段 C 文档中的七文件命令尚未包含该文件），否则图表接口会出现 `undefined reference`。
- 本次改动需由吴宇萱本人复核并用自己的 Git 账号提交，提交后把 commit hash 填入此处并同步给 A/C。
