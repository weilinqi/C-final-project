# D 模块 M2：统计验证与调试记录

> 提交人：吴宇萱（D，学号 26123339）  
> 阶段：M2 基础统计实现与验证（2026-12-22 收尾修订）  
> 关联：`src/service_stat.cpp`、`include/service_stat.h`、`tests/d-m2.cpp`、`tools/test-d-m2.ps1`、`tests/d-m2-expected.txt`、`docs/D-统计口径说明.md`、`docs/D-M2-单科字段调整建议.md`、`docs/D-M1接口交接记录.md`  
> 依据：A《给 D 的 M2 收尾任务说明》《M2 分工与验收计划》《A-M2-交接与验证》

## 1. 本次交付

| 文件 | 内容 |
|---|---|
| `src/service_stat.cpp` | `calcExamStats`、`calcSubjectStats` 实现；四个 M3 函数可链接安全占位 |
| `tests/d-m2.cpp` | **真实 C++ 验证程序**：使用真实 `ExamList` / `StudentList` / `ScoreList`，按 `data/*.txt` 原样录入 E01/E02/E03，并覆盖 A 第六节全部边界场景；只依赖 `include/list.h` 与 `include/service_stat.h`，不依赖 B 的文件加载器 |
| `tools/test-d-m2.ps1` | 可重复执行的编译运行脚本（`-Compiler` 可指定 GCC 路径），C++17、`-Wall -Wextra -Wpedantic` |
| `tests/d-m2-expected.txt` | 手算对照的预期输出与关键指标表 |
| `docs/D-统计口径说明.md` | 同步实现行为的边界描述与 A 反馈 |
| `docs/D-M1接口交接记录.md` | 修正无完整学生、无数据单科、数组容量与无效考试契约 |
| `docs/D-M2-单科字段调整建议.md` | 按 A 第五节细化方案 A 确认后的实现计划，状态保持待确认 |
| 本文件 | 验证来源分层、场景覆盖、调试问题、向 C 交接、待确认项 |

未改公共头文件；未改 A/B/C 文件；趋势、强弱科、进步榜与图表属 M3，仍为占位。

## 2. 口径与实现行为对照

- 总分统计人群：该场所有计入科目都有有效成绩的学生（"成绩完整"），完整零分计入，缺任意计入科目者排除。
- 单科统计人群：该科有有效成绩的学生；缺考不进分母，有效零分计入。
- 比例（`rate` / `passRate`）统一为 `0~1`，由 C 显示为百分数；及格线为满分 × 0.6。
- 五档按得分率：<60%、60%~<70%、70%~<80%、80%~<90%、≥90%。
- 所有除法前先判分母 > 0；无数据全部返回 0，不产生 `nan`。
- **总分无完整学生时**：总分六项字段与 `distribution[5]` 为 0，但 `subjects[9]` 仍按九科填充科目下标与考试满分，有单科成绩者照常计算。
- **单科无数据（含不考科目）**：计入科目保留该场 `fullScore`，以 `validCount = 0` 表达无数据，其余数值为 0；不考科目 `fullScore = 0`。
- **考试不存在**：`calcExamStats` 将 `out` 全部数值字段与数组清零、`examId` 原样回填；`calcSubjectStats` 返回 0 且不写数组。
- **数组容量**：`calcSubjectStats` 返回 `min(maxOut, 9)`；`out == nullptr` 或 `maxOut <= 0` 返回 0。

## 3. 验证来源分层（按执行环境如实标注）

### 3.1 A（组长）复核证据 —— 真实 GCC 编译运行

- **执行人 / 日期**：组长 A 韦林琪，2026-12-22。
- **环境**：已配置的 MinGW-w64 GCC 16.2.0，结合真实链表及 B 当前加载器。
- **结果**：对 D 当前 `src/service_stat.cpp` 执行 **26 项样例与边界检查，结果通过**。
- **已知指标**：E01 总分（人数 4、平均 712、最高 1050、最低 0、及格率 0.75、五档 1/0/0/2/1）、E01 数学（人数 4、平均 103.5、得分率 0.69、及格率 0.75）、E02（完整 3、平均 704、物理化学不考）、E03（平均 730.25）、空学生链表/全缺考/仅一人/缺一科、数组容量（空指针、容量 0、容量小于 9）、无效考试，以及 `SubjectRate` 字段缺口确认。
- **来源**：`A-给D的M2任务说明.md` 第一节、第六节。D 未直接持有该次运行的逐项输出，此处仅记录 A 提供的已知指标与核对日期；完整逐项输出以 A 本地记录为准。

### 3.2 本次（2026-12-22）实际执行结果 —— 环境受限，未产生 C++ 运行输出

- 本次 D 的执行环境再次核对：`PATH` 无 `g++`/`clang++`，项目配置路径 `C:\msys64-codex\ucrt64\bin\g++.exe` 不存在，winget 与 pip 安装编译器均因网络受限失败。**因此本次没有真实 C++ 运行输出，不将手算预期冒充实际输出。**
- 已在组长 GCC 16.2.0 环境中可直接复现的命令（项目根目录，PowerShell）：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-d-m2.ps1
# 或指定编译器：
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-d-m2.ps1 -Compiler 'C:\msys64-codex\ucrt64\bin\g++.exe'
```

- 脚本使用真实 `src/list.cpp` + `src/service_stat.cpp` + `tests/d-m2.cpp`，编译到 `build/d-m2-tests/d-m2-tests.exe`；通过的输出末行应为 `D M2 checks 119, failures 0`（预期对照见 `tests/d-m2-expected.txt`）。请组长在已配置环境执行后，把实际输出补入本节。

### 3.3 2026-12-19 静态解析（非运行结果）

- 用 tree-sitter-cpp 解析 `src/service_stat.cpp`，无 ERROR / missing 节点；声明与定义语法正确。
- 同时做过冻结签名逐字比对 28/28 通过（M1 阶段）。
- 以上均为静态检查，不能替代真实编译运行。

### 3.4 2026-12-19 Python 同口径复算（非 C++ 运行结果）

用 Python 解析真实 `data/*.txt` 三文件、严格按 `service_stat.cpp` 口径复算，结果 `RESULT: PASS`：

| 指标 | 预期 | 复算实际 | 结论 |
|---|---|---|---|
| E01 validCount | 4 | 4 | 通过 |
| E01 总分序列 | 899/0/1050/899 | 899/0/1050/899 | 通过 |
| E01 averageTotal | 712 | 712.0 | 通过 |
| E01 max/min | 1050 / 0 | 1050 / 0 | 通过 |
| E01 passRate | 0.75 | 0.75 | 通过 |
| E01 distribution | 1/0/0/2/1 | 1/0/0/2/1 | 通过 |
| 数学 validCount | 4 | 4 | 通过 |

### 3.5 手算对照（E01，真实 data 文件）

E01 满分：语数英各 150，其余各 100，总满分 1050。逐行读 `scores.txt` 的 E01 记录：

| 学号 | 九科是否完整 | 总分 | 是否计入总分统计 |
|---|---|---|---|
| 20230101 | 完整 | 899 | 是 |
| 20230102 | 完整（全 0） | 0 | 是 |
| 20230103 | 完整（满分） | 1050 | 是 |
| 20230104 | 数学缺考 | 670 | 否 |
| 20230105 | 全缺考 | 0 | 否 |
| 00000006 | 完整 | 899 | 是 |

据此手算：有效人数 4；总分 899/0/1050/899；平均 712；最高 1050、最低 0；及格线 630，达标 3 人 → 0.75；五档 1/0/0/2/1。与 M2 计划给出的预期值一致。数学有效 4 人（赵六数学缺考、陈七全缺考），平均 103.5，满分 150，得分率 0.69，及格 3/4 = 0.75。

E02 完整 3 人：752 / 510 / 850，平均 704；物理化学不考。E03 完整 3 人：750.75 / 540 / 900，平均 730.25。

## 4. 场景覆盖对照（A 第六节）

| A 要求场景 | `tests/d-m2.cpp` 对应函数 | 核对内容 |
|---|---|---|
| E01 总分 | `verifyE01` | 人数 4、平均 712、最高 1050、最低 0、及格率 0.75、五档 1/0/0/2/1 |
| E01 数学 | `verifyE01` | 独立单科与嵌入 `ExamStats.subjects` 均核对人数 4、平均 103.5、得分率 0.69、及格率 0.75 |
| E02 | `verifyE02` | 完整 3、平均 704，物理化学不考 `fullScore=0`、`validCount=0` 且仍占位 |
| E03 | `verifyE03` | 平均 730.25、五档 0/1/0/1/1 |
| 空学生链表、全缺考、仅一人 | `verifyEmptyAndAllAbsent`、`verifySingleStudentAndMissingOne` | 人数、分母、最高最低、无数据行为、完整零分合法 |
| 缺一科 | `verifySingleStudentAndMissingOne` | 该生排除总分，其他单科仍按各科有效成绩统计 |
| 总分无完整学生但有单科成绩 | `verifyNoCompleteButSomeSubject` | 总分全 0 但 `subjects` 照常填充；单科无数据仍保留考试满分 |
| 返回数组 | `verifyArrayCapacityAndInvalidExam` | nullptr、容量 0、-1、1、4、16 均对应返回 0/1/4/9 |
| 无效考试与重复调用 | `verifyArrayCapacityAndInvalidExam` | 先污染 `out` 再调用，总分全重置且 `examId` 回填；连续切换考试无残留 |
| M3 占位可链接 | `verifyM3Placeholders` | 四个函数返回 0、无输出 |
| 单科最高最低与五档（新字段确认后） | 待方案 A 确认后扩充 | 当前公共头文件无新字段，不实现 |

## 5. 调试问题记录（真实发生）

1. **数学有效人数期望写错**：初版验证程序按"5 人"断言，复算得 4 人。原因：赵六数学为 `-`（缺考）、陈七全缺考，均不进数学分母；我误把赵六算入。修正期望为 4 人后通过。该错误属于验证脚本期望值，不是统计实现错误。
2. **编译器缺失**：项目脚本与 PATH 均无 g++，winget 下载 MSYS2 因网络失败，pip 安装 ziglang 因 100MB 包下载超时失败。2026-12-22 再次核对本执行环境仍无可用 GCC；按 A 说明如实记录限制，交付可复现源码与命令，真实运行以 A 的 GCC 16.2.0 复核为准。
3. **接口字段缺口**：M2 要求单科最高/最低/分数段，但冻结的 `SubjectRate` 无对应字段。按命名红线未擅自改公共头文件，另写 `D-M2-单科字段调整建议.md` 交 A/C 确认。
4. **文档与实现行为不一致（2026-12-22 修正）**：`D-统计口径说明.md` 与 `D-M1接口交接记录.md` 原写"无完整学生时清空 out / 考试不存在或无有效成绩返回 0"，与实现不符。已按实际实现统一为：仅考试不存在时全清零；无完整学生时仍填充 `subjects[9]`；考试存在时单科无数据保留 `fullScore` 且 `validCount=0`、`calcSubjectStats` 返回 `min(maxOut,9)`。

## 6. 向 C 交接（字段与行为）

### 6.1 人群与字段单位

| 项目 | 总分 `calcExamStats` | 单科 `calcSubjectStats` / `ExamStats.subjects` |
|---|---|---|
| 统计人群 | 该场所有计入科目都有有效成绩的学生（完整零分计入，缺科排除） | 该科有有效成绩的学生（缺考不进分母，有效零分计入） |
| `validCount` | 成绩完整人数；所有总分指标的分母 | 该科有效成绩人数；该科各率的分母 |
| 分数类字段 | `averageTotal` / `maxTotal` / `minTotal`：原始分，单位与总满分一致 | `averageScore` / `fullScore`：原始分，单位与该科满分一致 |
| 比例类字段 | `passRate`：`0~1`，及格线 = 总满分 × 0.6 | `rate` = `averageScore / fullScore`，`passRate` = 及格人数 / `validCount`；均为 `0~1` |
| 分数段 | `distribution[5]`：五档人数，下标 0~4 对应 <60%、60~<70%、70~<80%、80~<90%、≥90% | 当前 `SubjectRate` 无分数段字段；方案 A 确认后追加 |

### 6.2 无数据表示、返回数量与容量

- 无数据：所有比例与平均为 `0.0`；`validCount = 0`；不产生 `nan`。计入科目即使无人有成绩也保留该场 `fullScore`，以 `validCount = 0` 表达无数据；不考科目 `fullScore = 0`。
- 返回科目数量：`calcSubjectStats` 返回 `min(maxOut, 9)`，九科按 `SubjectIndex` 固定顺序（语文~生物）写入；`out == nullptr` 或 `maxOut <= 0` 返回 `0`，不写数组。
- 数组容量：调用方必须提供至少 `min(maxOut, 9)` 个 `SubjectRate`；`ExamStats::subjects` 固定 9 个。
- 考试不存在：`calcExamStats` 将 `out` 全部数值字段与 `subjects[9]` 清零、`examId` 原样回填；`calcSubjectStats` 返回 `0` 且不写数组。
- 总分无完整学生：`calcExamStats` 总分六项与 `distribution[5]` 为 0，但 `subjects[9]` 仍照常填充。
- 菜单调用建议：7.1 调 `calcExamStats`；7.2 调 `calcSubjectStats`。`validCount == 0`（总分或所选单科）或考试不存在时，打印"无数据/考试不存在"，不要显示 0 分误导。比例字段显示为 `值 * 100%`。

### 6.3 阶段占位状态

- `calcStudentTrend`、`calcClassTrend`、`findWeakSubjects`、`rankProgress` 属 M3，当前为可链接占位（返回 0 / 无输出），C 暂不应对其展示结果；图表 `chart::exportTrendHtml`、`exportRadarHtml` 同为 M3。
- 单科最高/最低/五档见 `D-M2-单科字段调整建议.md`，方案 A 确认前不可用。

## 7. 待确认项与 A 的实际反馈

| 编号 | 事项 | D 的建议 | 2026-12-22 状态 |
|---|---|---|---|
| 1 | 单科字段方案 A/B | 方案 A：在 `SubjectRate` 末尾追加 `maxScore`、`minScore`、`distribution[5]` | A 沿用方案 A 并给出字段定义，但**仍待 A/C 确认**；D 未改公共头文件 |
| 2 | 总分统计人群（完整零分生计入、缺科排除） | 以"成绩完整"为唯一人群，与总排名同源 | A 的 26 项检查按当前实现通过；**总分统计人群仍列为待组长确认** |
| 3 | 单科得分率口径 | 班级平均分 ÷ 满分 | 待全组确认 |
| 4 | 趋势 `rank=-1` 哨兵、强弱科阈值、进步榜范围 | 见 `D-统计口径说明.md` 第 10 节 | M3 待确认 |

> A 的反馈来源：`A-给D的M2任务说明.md` 第一节、第四节第 5 条、第五节。以上事项在确认前保持"待确认"，不因 26 项检查通过而标为已冻结。

## 8. 交付给组长的内容与提交说明

- 真实 C++ 测试源码 `tests/d-m2.cpp`、运行脚本 `tools/test-d-m2.ps1`、预期输出 `tests/d-m2-expected.txt`；实际运行命令见第 3.2 节。
- 修订后的 `D-统计口径说明.md`、`D-M1接口交接记录.md`、本记录，以及 `D-M2-单科字段调整建议.md` 的确认状态。
- 需由吴宇萱本人复核并用自己的 Git 账号提交；提交后把本人 commit hash 填入此处并同步给 A/C。
