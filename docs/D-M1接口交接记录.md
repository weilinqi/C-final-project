# D 模块 M1：接口交接记录（给 A / C）

> 提交人：吴宇萱（D，学号 26123339）  
> 阶段：M1 设计交接；M2 实现同步（2026-12-22）；M3 全部已确认接口生效同步（2026-12-25）；个人/班级与双组雷达补齐（2026-12-28）  
> 交付头文件：`include/service_stat.h`、`include/chart.h`  
> 实现状态：`src/service_stat.cpp` 八个统计函数与 `src/chart.cpp` 三个图表接口（含双组雷达重载）均已实现，依据 `docs/M3-公共接口与口径.md`

## 1. 交接范围与边界

- D 在 M1 交付：两个公共头文件 + 两份口径文档（`D-统计口径说明.md`、`D-图表输出规格.md`）+ 本交接记录。
- 所有签名来自总说明第 3.6、3.7 节，名称、返回类型、参数顺序、`const`、数组形式均未改动。
- 未新增公共类型、公共函数、全局变量；未修改 A/B/C 的任何文件。
- 当前仓库尚未提交 `model.h`、`list.h`、`service.h`，D 的头依赖按冻结定义核对，语法检查用临时桩完成，不写入仓库。

## 2. 结果类型交接

| 类型 | 字段 | 含义 | 调用方注意 |
|---|---|---|---|
| `SubjectRate` | `subject` | 科目下标（0~8，对应 `SubjectIndex`） | 数组顺序按九科固定顺序 |
| | `validCount` | 该科有有效成绩的学生数 | 缺考不进分母；为 0 时 `averageScore/rate/passRate` 均为 0，`fullScore` 仍保留考试满分 |
| | `averageScore` | 该科有效成绩平均分 | `validCount==0` 时为 0 |
| | `fullScore` | 该场该科满分 | 该场不考该科时为 0；计入但该科无人有成绩时仍保留该场满分 |
| | `rate` | 平均得分率 = 平均分 ÷ 满分 | 满分 0 时为 0 |
| | `passRate` | 该科及格率（≥满分×0.6） | `validCount==0` 时为 0 |
| | `maxScore` / `minScore` | 该科有效成绩最高/最低分（M3 首轮确认追加） | 用首个有效值初始化，含有效零分；无有效成绩为 0 |
| | `distribution[5]` | 该科有效成绩按得分率五档人数（M3 首轮确认追加） | 下标 0~4 对应 <60%、60~<70%、70~<80%、80~<90%、≥90%；及格与分界用两位小数整数交叉比较 |
| `ExamStats` | `examId` | 考试编号 | 输入无效考试时原样回填 |
| | `validCount` | 该场"成绩完整"学生数 | 与单科 `validCount` 人群不同，见统计文档 |
| | `averageTotal` / `maxTotal` / `minTotal` | 完整学生总分的平均/最高/最低 | 无完整学生时全 0 |
| | `passRate` | 总分及格率（≥总满分×0.6） | 总满分 0 时为 0 |
| | `distribution[5]` | 得分率分数段人数 | 下标 0~4 对应 <60%、60~70%、70~80%、80~90%、≥90% |
| | `subjects[9]` | 九科统计结果 | 考试不计入科目 `fullScore=0` |
| `TrendPoint` | `examId` | 考试编号 | 即使无数据也照填，保证与考试列表对齐 |
| | `averageScore` | 总分或单科平均/得分 | `rank<0` 时仅占位 0，不代表真实分数 |
| | `rate` | 得分率 | `rank<0` 时仅占位 0 |
| | `rank` | 名次 / 有效性标记 | **>0 真实名次；0 有数据无排名；<0 缺考或无数据**（此约定待全组确认） |

## 3. 统计函数交接

| 函数 | 输入 | 输出 | 缺科行为 | 无数据行为 |
|---|---|---|---|---|
| `calcExamStats` | `students`, `exams`, `examId`, `out` | void，填充 `out` | 缺任意计入科目者不计入总分统计人群 | 考试不存在 → `out` 全部清零，`examId` 原样回填；考试存在但无完整学生 → 总分六项与分布为 0，**`subjects[9]` 仍按九科填充下标与考试满分** |
| `calcSubjectStats` | `students`, `exams`, `examId`, `out[]`, `maxOut` | 返回 `min(maxOut, 9)`；`out==nullptr` 或 `maxOut<=0` 返回 0 | 该科缺考者不进该科分母 | 考试不存在或空指针/容量 ≤0 → 返回 0 且不写数组；考试存在时即使某科无有效成绩也占一个 `SubjectRate`：计入科目保留 `fullScore` 且 `validCount=0`，不考科目 `fullScore=0` |
| `calcStudentSubjectRates` | `students`, `exams`, `studentId`, `examId`, `out[]`, `maxOut` | 返回 `min(maxOut, 9)`；有效单科 `validCount=1`，`averageScore=maxScore=minScore=本人得分`，五档对应位为 1 | 个人该科缺考/不考 → `validCount=0`、计入科目保留 `fullScore`、其余数值与分布 0 | 学生或考试不存在、空数组、容量 ≤0 → 返回 0 且不写数组 |
| `calcClassSubjectRates` | `students`, `exams`, `className`, `examId`, `out[]`, `maxOut` | 返回 `min(maxOut, 9)`；仅统计该班有效成绩 | 该班该科缺考不进分母；有效零分计入人数与分布；计入科目保留满分，不考科目满分与人数 0 | 班级或考试不存在、班级名为空、空数组、容量 ≤0 → 返回 0 且不写数组 |
| `calcStudentTrend` | `students`, `exams`, `studentId`, `subject`, `out[]`, `maxOut` | 返回点数（≤`maxOut`），按日期升序、同日编号字典序 | 缺考/不考/无记录/无可比总分 → `rank=-1`；单科有效点 `rank=0`；个人总分有效点 `rank` 为两位小数精度并列跳号名次 | 学生不存在、`subject` 非法、空输出或非正容量 → 返回 0 |
| `calcClassTrend` | `students`, `exams`, `className`, `subject`, `out[]`, `maxOut` | 返回点数（≤`maxOut`），与个人趋势同序 | 无成绩完整学生（总分）或无该科成绩者（单科）→ `rank=-1`；有效点 `rank=0` | 班级无匹配学生、非法科目、空输出或非正容量 → 返回 0 |
| `findWeakSubjects` | `students`, `exams`, `examId`, `threshold`, `out[]`, `maxOut` | 返回薄弱科数（≤`maxOut`），按九科顺序 | 缺考不进分母；只判计入、满分>0、`validCount>0` 且 `rate<threshold` 的科目 | 阈值超出 `[0,1]`（含 NaN）、考试不存在、空输出或非正容量 → 返回 0 |
| `rankProgress` | `students`, `exams`, `firstExamId`, `secondExamId` | void，控制台输出进退步榜与汇总 | 只比较两场均成绩完整者可排名学生；进步值=前场名次−后场名次，降序、同值学号升序 | 任一考试不存在、同一场或无可比学生 → 输出提示后返回 |

## 4. 图表函数交接

| 函数 | 输入 | 输出 | 空数据行为 |
|---|---|---|---|
| `exportTrendHtml` | `filePath`, `title`, `points[]`, `count` | bool：成功 `true` | `count<=0`、`points==nullptr`、全无有效点、非有限值或写入失败 → `false`，不生成文件；`rank<0` 点画空心并断线 |
| `exportRadarHtml`（单组） | `filePath`, `title`, `studentName`, `rates[]`, `count` | bool：成功 `true` | `count<=0`、`rates==nullptr`、全无有效科目、非法 `subject` 下标、非有限值或写入失败 → `false`，不生成文件；`validCount==0` 科目标"无数据" |
| `exportRadarHtml`（双组重载） | `filePath`, `title`, `studentName`, `studentRates[]`, `className`, `classRates[]`, `count` | bool：成功 `true` | 两组均任一为空指针、`count<=0`、两组全无有效科目、非法或重复 `subject` 下标、非有限值或写入失败 → `false`；按公共九科画双系列与图例，某系列无数据画空心点并标"无数据" |

- 写出采用临时文件 + 备份替换，失败时清理临时文件并恢复已有有效文件；所有外来文本（标题、姓名、班级、考试编号）写入 HTML/SVG 前转义 `& < > " '`。

## 5. C 菜单调用顺序（建议，供集成参考）

1. 统计类菜单项：读取用户选择的考试编号/学生/班级 → 调用对应 `stats::*` 函数 → 把结果传给 `ui_menu` 的输出函数打印表格。
2. 图表类菜单项：先调用 `stats::calcStudentTrend` 或 `calcClassTrend` 得到 `TrendPoint[]`，若返回点数 0 则打印"暂无可显示的统计数据"并结束；否则拼好 `filePath` 调用 `chart::exportTrendHtml`，按返回值打印成功/失败提示。
3. 雷达图菜单项：先调用 `stats::calcSubjectStats` 得到 `SubjectRate[]`，若返回 0 则打印提示；否则调用单组 `chart::exportRadarHtml(filePath, title, studentName, rates, count)`。
4. 个人/班级与双组对比菜单项（同一场考试）：

```cpp
SubjectRate studentRates[SUBJECT_COUNT];
SubjectRate classRates[SUBJECT_COUNT];
const int nStudent = stats::calcStudentSubjectRates(
    students, exams, studentId, examId, studentRates, SUBJECT_COUNT);
const int nClass = stats::calcClassSubjectRates(
    students, exams, className, examId, classRates, SUBJECT_COUNT);
if (nStudent == 0 || nClass == 0) {
    std::cout << "暂无可显示的统计数据\n";
} else {
    bool ok = chart::exportRadarHtml(filePath, title, studentName,
                                     studentRates, className, classRates, 9);
    std::cout << (ok ? ("导出成功：" + filePath) : "导出失败") << "\n";
}
```

   个人强弱项标签可直接用 `studentRates[i].rate`（`validCount > 0` 时）按 `<60%` 弱、`≥90%` 强、其余普通显示；班级与全体同理，标题须写明对象。
5. 进步榜菜单项：读取两场考试编号 → 调用 `stats::rankProgress`，函数内部直接输出。
6. C 只使用 `service.h`（含 `service_query.h`、`service_stat.h`）与 `chart.h`，不访问 D 的 `.cpp` 内部实现。

## 6. 待全组确认后才能冻结的事项

1. 总分统计人群与 `validCount` 口径（完整零分生计入、缺科生排除）。
2. `TrendPoint.rank` 的 `<0` 哨兵约定（改字段语义，需 A 与全组同意）。
3. 单科得分率口径（班级平均分÷满分；单场单科满分固定时与"各人得分率取平均"数学等价，统一文档表述即可）。
4. 空数据契约统一为 `count<=0` 返回 `false`、提示交给 C。
5. 雷达图九科名称复用 `SUBJECT_NAMES`、缺考科目图例规则。

> 上述事项在评审确认前，实现不得写死；若评审改动，先同步修改两份口径文档与本记录，再由 D 在 M2 实现。  
> 2026-12-23 同步：总分统计人群采用当前实现的"成绩完整"口径，其正式确认状态由 A 记录；单科字段方案 A 仍待 A 明确确认并协调公共头文件同步。  
> 2026-12-25 同步：单科字段方案 A 已按 A《给 D 的 M3 任务说明》第 2、3 节首轮确认生效；四个特色统计函数与两个图表接口已实现。  
> 2026-12-28 同步：A 的 `docs/M3-公共接口与口径.md` 已确定 `calcStudentSubjectRates`、`calcClassSubjectRates` 与双组 `exportRadarHtml` 重载签名；D 已补齐 `include/service_stat.h`、`include/chart.h` 声明与对应实现、测试，C 可直接按第 5 节示例接入菜单。此前标注"待确认"的口径均以该文档为准。
