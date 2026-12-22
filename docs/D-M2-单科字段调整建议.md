# D 模块 M2：单科统计结果字段调整建议（待 A/C 确认）

> 提交人：吴宇萱（D，学号 26123339）  
> 性质：**建议，不是已生效的接口**。在 A 与全组确认前，`include/service_stat.h` 保持 M1 冻结版本不变，实现不认为新字段存在。  
> 触发原因：M2 计划第六节第 5 条要求补足"单科最高分、最低分和分数段"，但 M1 冻结的 `SubjectRate` 没有这些字段。  
> 2026-12-22 状态同步：A《给 D 的 M2 收尾任务说明》第五节沿用方案 A 并给出相同字段定义，明确**仍待 A/C 确认**；本次收尾不修改公共头文件，也不实现新字段。

## 1. 问题

- 课程与 M2 计划都要求单科统计包含最高分、最低分、分数段。
- 冻结接口 `SubjectRate`（service_stat.h）当前字段：`subject`、`validCount`、`averageScore`、`fullScore`、`rate`、`passRate`。没有 max/min/distribution。
- D 不能擅自新增公共字段（M1 命名红线：新增公共名称必须先停下申请组长确认）。

## 2. 现状可实现的部分

在不改公共接口的前提下，`src/service_stat.cpp` 已实现并验证：

- `calcExamStats`：总分有效人数、平均、最高、最低、及格率、五档分数段，并填充 `subjects[9]` 九科结果。
- `calcSubjectStats`：每科有效人数、平均分、平均得分率、及格率；缺考跳过，有效零分计入，不考科目 `fullScore=0`。
- 九科统计结果中 `ExamStats::subjects[i]` 复用了 `SubjectRate`，因此单科最高/最低/分数段目前**没有位置传递**。

## 3. 建议的字段调整（二选一，请 A 定夺）

### 方案 A（推荐）：扩展 `SubjectRate`

在 `SubjectRate` 末尾追加字段，不改动已有字段顺序与含义，对现有调用点兼容：

```cpp
struct SubjectRate {
    SubjectIndex subject;
    int validCount = 0;
    double averageScore = 0.0;
    double fullScore = 0.0;
    double rate = 0.0;
    double passRate = 0.0;
    // 以下为 M2 建议新增：
    double maxScore = 0.0;       // 该科有效成绩最高分，无有效成绩时为 0
    double minScore = 0.0;       // 该科有效成绩最低分，无有效成绩时为 0
    int distribution[5] = {0};   // 该科得分率五档人数，口径与总分分布一致
};
```

- 优点：单科结果自包含，C 显示单科统计时一次取齐。
- 代价：改了公共头文件，需 A 统一修改并通知 C；D 在确认前不改头文件。

### 方案 B：不改 `SubjectRate`，新增独立统计函数

保留 `SubjectRate` 不变，新增一个返回单科完整指标的函数（例如 `calcSubjectDetail`），在 `service_stat.h` 增加一个新类型与新函数。

- 优点：不动现有类型。
- 代价：**新增公共类型与公共函数**，红线更重，需要 A 和全组评审；C 也要新增菜单调用与显示。因此不推荐。

## 4. 确认后的实现计划（仅方案 A）

按 A《给 D 的 M2 收尾任务说明》第五节，确认后在 `SubjectRate` 末尾追加：

```cpp
double maxScore = 0.0;
double minScore = 0.0;
int distribution[5] = {0};
```

1. 由 A 协调公共头文件变更并通知 C，D 不改公共头文件、不提前实现。
2. D 在 `fillSubjectRate()` 中同步计算：
   - `maxScore` / `minScore`：遍历该科有效成绩取最大/最小；有效零分正常计入最低分及分数段；无有效成绩保持 0。
   - `distribution[5]`：按该科得分率 `score / fullScore` 划分五档，即低于 60%、60% 至低于 70%、70% 至低于 80%、80% 至低于 90%、90% 及以上。
   - 无有效成绩或不考科目按约定初始化全部新字段；科目下标与满分含义与现有字段保持一致。
3. 同步 `resetExamStats()`、独立单科结果（`calcSubjectStats`）以及嵌入 `ExamStats.subjects` 的结果，检查重复调用清零与无效考试路径。
4. C 在菜单 7.2 单科统计中显示最高/最低/五档人数；D 通知 C 新字段名称、含义、有效人数和显示规则，补一组可手算核对的数据（含 0%、60%、70%、80%、90%、100% 分界）。
5. D 更新 `D-统计口径说明.md` 与交接记录，扩充 `tests/d-m2.cpp` 覆盖新分界与重复调用清零。

## 5. 待确认清单

| 编号 | 问题 | D 的建议 | 状态 |
|---|---|---|---|
| 1 | 采用方案 A 还是方案 B | 方案 A（扩展 `SubjectRate`） | 待 A/C 确认 |
| 2 | 五档口径是否与总分一致 | 一致（按得分率五档） | 待确认 |
| 3 | 无有效成绩时 max/min 填 0 是否可接受 | 可接受，与其余字段一致 | 待确认 |
| 4 | 不考科目是否也占一个 `SubjectRate` | 占，`fullScore=0`、其余 0 | 待确认 |

> 未确认前，D 不修改公共头文件，也不实现上述新字段；M2 已交付的总分与单科统计不依赖本建议。
