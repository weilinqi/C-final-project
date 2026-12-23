# D 模块 M1：接口交接记录（给 A / C）

> 提交人：吴宇萱（D，学号 26123339）  
> 阶段：M1 设计交接；2026-12-22 按 M2 实现同步修正行为描述，**不宣称 M3 功能已实现**  
> 交付头文件：`include/service_stat.h`、`include/chart.h`（本次新建/补全，仅声明）  
> 实现状态：`src/service_stat.cpp` 已实现 `calcExamStats` 与 `calcSubjectStats`（M2）；四个 M3 函数仍为安全占位；`src/chart.cpp` 属 M3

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
| `calcStudentTrend` | `students`, `exams`, `studentId`, `subject`, `out[]`, `maxOut` | 返回点数 | 该场缺考/不考 → 生成 `rank=-1` 占位点 | 学生不存在 → 返回 0；`subject` 越界暂按 `ALL_SUBJECTS`（待确认） |
| `calcClassTrend` | `students`, `exams`, `className`, `subject`, `out[]`, `maxOut` | 返回点数 | 无成绩完整学生（总分）或无该科成绩者（单科）→ `rank=-1` 占位点 | 班级无匹配学生 → 返回 0 |
| `findWeakSubjects` | `students`, `exams`, `examId`, `threshold`, `out[]`, `maxOut` | 返回薄弱科数（≤`maxOut`） | 缺考不进分母；只判计入且满分>0 的科目 | 无数据 → 返回 0 |
| `rankProgress` | `students`, `exams`, `firstExamId`, `secondExamId` | void，控制台输出 | 缺科学生不参与排名 | 任一考试不存在或无可比学生 → 输出提示后返回 |

## 4. 图表函数交接

| 函数 | 输入 | 输出 | 空数据行为 |
|---|---|---|---|
| `exportTrendHtml` | `filePath`, `title`, `points[]`, `count` | bool：成功 `true` | `count<=0` 或 `points==nullptr` → `false`，不生成文件；`rank<0` 点画空心并断线 |
| `exportRadarHtml` | `filePath`, `title`, `studentName`, `rates[]`, `count` | bool：成功 `true` | `count<=0` 或 `rates==nullptr` → `false`，不生成文件；`validCount==0` 科目标"无数据" |

## 5. C 菜单调用顺序（建议，供集成参考）

1. 统计类菜单项：读取用户选择的考试编号/学生/班级 → 调用对应 `stats::*` 函数 → 把结果传给 `ui_menu` 的输出函数打印表格。
2. 图表类菜单项：先调用 `stats::calcStudentTrend` 或 `calcClassTrend` 得到 `TrendPoint[]`，若返回点数 0 则打印"暂无可显示的统计数据"并结束；否则拼好 `filePath` 调用 `chart::exportTrendHtml`，按返回值打印成功/失败提示。
3. 雷达图菜单项：先调用 `stats::calcSubjectStats` 得到 `SubjectRate[]`，若返回 0 则打印提示；否则调用 `chart::exportRadarHtml`，按返回值提示。
4. 进步榜菜单项：读取两场考试编号 → 调用 `stats::rankProgress`，函数内部直接输出。
5. C 只使用 `service.h`（含 `service_query.h`、`service_stat.h`）与 `chart.h`，不访问 D 的 `.cpp` 内部实现。

## 6. 待全组确认后才能冻结的事项

1. 总分统计人群与 `validCount` 口径（完整零分生计入、缺科生排除）。
2. `TrendPoint.rank` 的 `<0` 哨兵约定（改字段语义，需 A 与全组同意）。
3. 单科得分率口径（班级平均分÷满分；单场单科满分固定时与"各人得分率取平均"数学等价，统一文档表述即可）。
4. 空数据契约统一为 `count<=0` 返回 `false`、提示交给 C。
5. 雷达图九科名称复用 `SUBJECT_NAMES`、缺考科目图例规则。

> 上述事项在评审确认前，实现不得写死；若评审改动，先同步修改两份口径文档与本记录，再由 D 在 M2 实现。  
> 2026-12-23 同步：总分统计人群采用当前实现的"成绩完整"口径，其正式确认状态由 A 记录；单科字段方案 A 仍待 A 明确确认并协调公共头文件同步，未确认前不修改 `SubjectRate`。
