# D 模块 M1：统计口径与规则定稿

> 提交人：吴宇萱（D，学号 26123339）  
> 阶段：M1 设计冻结，不要求功能实现完成  
> 关联文件：`include/service_stat.h`、`src/service_stat.cpp`（M1 只定稿接口与规则，不写实现）  
> 依据：`AI开发说明-学生成绩管理系统.md` 第 3.6 节、`成绩管理系统-M1分工与第一阶段计划.md` 第五部分

## 1. 已确认的身份与边界

- 我是吴宇萱，角色 D，负责总分与单科统计、趋势分析、强弱项、HTML/SVG 图表和调试记录。
- 可修改文件仅限：`include/service_stat.h`、`src/service_stat.cpp`、`include/chart.h`、`src/chart.cpp`。
- 本次只定稿统计口径，不修改其他成员文件，不新增公共接口。
- 使用的公共类型与函数全部来自 `service_stat.h`、`chart.h` 冻结接口：`SubjectRate`、`ExamStats`、`TrendPoint`、`stats::calcExamStats`、`stats::calcSubjectStats`、`stats::calcStudentTrend`、`stats::calcClassTrend`、`stats::findWeakSubjects`、`stats::rankProgress`。
- 小组已定、不可擅自更改：九科顺序、`ExamNode/StudentNode/ScoreNode` 字段、数据文件格式、函数名与参数、缺科用 `-` 表示、总分排名只纳入该场所有计入科目都有成绩的学生。

## 2. 数据读取前提

1. 九科固定顺序：语文、数学、英语、物理、化学、政治、历史、地理、生物；下标 0~8 与 `SubjectIndex` 一致。
2. `ExamNode::fullScore[i]` 是该场考试第 i 科满分；`ExamNode::included[i]` 表示是否计入。满分字段为 `-` 时由 B 的解析规则置为 `included[i] = false`、`fullScore[i] = 0.0`。
3. `ScoreNode::hasScore[i]` 表示该科是否有有效成绩。缺考、不考、非法成绩都表现为 `hasScore[i] = false`，统计时一律跳过，不按 0 分计入。
4. `ScoreNode::total` 只累加该场考试中 `included[i] == true` 且 `hasScore[i] == true` 的科目得分；缺科学生的 `total` 可能只是部分科目之和，但仅用于显示，不参与总排名。
5. 统计模块只读取 `StudentList/ExamList/ScoreList` 的公开方法遍历链表，不读写文件、不调用 `query::*`。

## 3. 总分统计：`stats::calcExamStats`

输入 `examId` 无效（考试链表中找不到）或没有有效成绩时，清空 `out`：`examId` 置为传入值，其他数值字段和数组置 0。

| 字段 | 计算规则 |
|---|---|
| `examId` | 传入的考试编号原样填入 |
| `validCount` | 该场考试中存在 ScoreNode 的学生人数（有成绩结点即计入，缺科学生也计入） |
| `averageTotal` | 有有效总分的学生的 `ScoreNode::total` 之和 ÷ 有有效总分的人数；缺科学生是否算“有效总分”按第 4 节总排名口径单独标记，平均总分只统计总分大于 0 的学生 |
| `maxTotal` / `minTotal` | 在参与平均总分计算的学生中取最大/最小值 |
| `passRate` | 总分及格人数 ÷ 参与总分计算人数；总满分 = 所有计入科目的满分之和，及格线 = 总满分 × 0.6；总满分为 0 时跳过，返回 0 |
| `distribution[5]` | 按总分得分率分段：0: <60%，1: 60%~<70%，2: 70%~<80%，3: 80%~<90%，4: ≥90%；满分 0 时全 0 |
| `subjects[SUBJECT_COUNT]` | 九科统计结果，逐科调用与 `calcSubjectStats` 相同的内部规则填充；考试不计入的科目 `fullScore=0`、其他字段 0 |

边界：`validCount == 0`、分母为 0、满分 0 时一律返回 0，不产生 `nan` 或除零。

## 4. 单科统计：`stats::calcSubjectStats`

- 返回实际填充的科目数（最多 `maxOut` 个，且不超过 `SUBJECT_COUNT`）。
- 遍历九科，对每一科：
  - `subject`：当前科目下标。
  - `fullScore`：`ExamNode::fullScore[i]`；若 `included[i] == false` 或满分 ≤ 0，该科不填统计值，`validCount=0`、其余 0。
  - `validCount`：该场考试中该科 `hasScore[i] == true` 的学生数；缺考不进入分母。
  - `averageScore`：有效成绩之和 ÷ `validCount`；无有效成绩时为 0。
  - `rate`：班级平均得分率 = `averageScore / fullScore`；满分 0 时为 0。
  - `passRate`：该科有效成绩中 ≥ `fullScore × 0.6` 的人数 ÷ `validCount`；无有效成绩时为 0。
- 注意：小程序课程设计要求“单科统计口径由 D 起草”，这里明确得分率用**班级平均分除以满分**，及格线为满分的 60%。若全组评审决定改用“先算每人得分率再平均”，需修改本文件并重新确认。

## 5. 个人趋势：`stats::calcStudentTrend`

- 参数 `subject` 取 `ALL_SUBJECTS` 或 0~8；越界值按 `ALL_SUBJECTS` 处理（待评审确认）。
- 按 `ExamList` 中考试结点顺序（B 的加载顺序，即数据文件中的考试日期/编号顺序）逐场生成一个 `TrendPoint`。
- `TrendPoint` 字段：
  - `examId`：考试编号。
  - `averageScore`：该学生该场的总分（`subject == ALL_SUBJECTS`）或指定科目得分；缺考/不考该科时返回 0。
  - `rate`：得分率 = 得分 ÷ 该场对应满分（总分满分 = 所有 `included && fullScore>0` 科目的满分之和）；满分 0 时为 0。
  - `rank`：该学生在 `rankExam` 口径下的总分排名；单科趋势的 rank 字段暂置 0（若需要单科排名，需向 A 申请扩展接口，M1 不新增）。
- 只填充 `maxOut` 个点，返回实际点数；学生不存在返回 0。

## 6. 班级趋势：`stats::calcClassTrend`

- 按考试顺序逐场生成 `TrendPoint`。
- `averageScore`：该班学生该场的平均分，口径与 `calcExamStats::averageTotal`（总分）或 `calcSubjectStats::averageScore`（单科）一致。
- `rate`：对应平均得分率，口径与第 3、4 节一致。
- `rank` 字段在班级趋势中无意义，固定填 0。
- 只填充 `maxOut` 个点，返回实际点数；班级字符串为空或无匹配学生时返回 0。

## 7. 强弱科：`stats::findWeakSubjects`

- 阈值 `threshold` 为得分率阈值，例如 0.6 表示 60%。
- 返回得分率低于阈值的科目数（即薄弱科），最多 `maxOut` 个。
- 只在考试计入且满分 > 0 的科目中判定；`hasScore` 无效成绩不进入分母。
- 课程设计说明建议：得分率 ≥ 90% 为强项，< 60% 为薄弱项。本函数只返回薄弱科；强项可由 `calcSubjectStats` 的 `rate >= 0.9` 自行判定，无需新增公共接口。

## 8. 进步榜：`stats::rankProgress`

- 比较两场考试的总分排名变化，在控制台输出结果。
- 排名口径沿用 `query::rankExam`：只纳入该场所有计入科目都有成绩的学生；缺科学生不参与总排名。
- 对同时参与两场排名的学生，计算 `进步 = 第一场排名数值 − 第二场排名数值`（正数表示名次前进）。
- 输出按进步值降序，前若干名为进步榜，倒数为退步榜；同进步值时按学号升序稳定输出。
- 不新增公共函数；若两场考试任一不存在或没有可比较学生，输出提示后返回。

## 9. 除零与异常数据处理

- 所有除法前先判断分母 > 0。
- 缺考/不考/非法成绩：`hasScore[i] = false`，跳过，不按 0 分计入。
- 总分满分为 0 或有效人数为 0：对应统计值填 0，不产生 `nan`。
- `calcSubjectStats` 和 `calcStudentTrend` 返回的数组点数受 `maxOut` 限制，调用方不得越界读取。

## 10. M1 需要全组确认的问题

1. `averageTotal` 是否只统计九科全部计入科目都有成绩的学生？本稿暂定“有成绩结点且 total>0 即计入平均”，但总排名仍只纳入成绩完整者。
2. 单科得分率采用“班级平均分 ÷ 满分”还是“先算每人得分率再平均”？本稿采用前者。
3. 进步榜的“名次变化”只对同时参加两场排名的学生计算，是否认可？
4. 强弱科阈值是否采用 90% 强、60% 弱？
5. 个人趋势的 `rank` 对单科趋势填 0，是否接受 M1 暂不实现单科排名？

> 以上问题未经全组确认前，代码实现不得写死与本文不同的口径；若评审有改动，先修改本文并重新确认，再改 `service_stat.cpp`。
