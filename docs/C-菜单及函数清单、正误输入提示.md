# 学生成绩管理系统 —— 菜单、函数清单与提示文案（C 张梓玥 · M1 交付物）

> 负责模块：查询、增删改、手写排序、排名、菜单、输入交互、测试用例。
> 负责文件：`include/service_query.h`、`src/service_query.cpp`、`include/ui_menu.h`、`src/ui_menu.cpp`。
> 本文件冻结 M1 的菜单结构、函数清单、输入输出规范与成功/失败提示文案。改动公共接口需先经组长 A 确认。

---

## 一、菜单结构定稿

主菜单显示于程序启动、数据加载完成后，反复显示直到选择「退出」。

```text
========== 学生成绩管理系统 ==========
 1. 学生信息管理
 2. 考试信息管理
 3. 成绩信息管理
 4. 查询
 5. 排序
 6. 排名
 7. 统计
 8. 分析与图表
 9. 保存数据
 0. 退出
======================================
请选择（0-9）：
```

子菜单层级与对应调用：

| 主菜单项 | 子菜单项 | 调用函数（命名空间::函数） | 模块 |
|---|---|---|---|
| 1 学生信息管理 | 1.1 新增学生信息 | `query::addStudent` | C |
| | 1.2 删除学生信息 | `query::removeStudent` | C |
| | 1.3 修改学生信息 | `query::updateStudent` | C |
| 2 考试信息管理 | 2.1 新增考试 | `query::addExam` | C |
| | 2.2 删除考试 | `query::removeExam` | C |
| | 2.3 修改考试 | `query::updateExam` | C |
| 3 成绩信息管理 | 3.1 新增成绩 | `query::addScore` | C |
| | 3.2 修改成绩 | `query::updateScore` | C |
| | 3.3 删除成绩 | `query::deleteScore` | C |
| 4 查询 | 4.1 按学号查询 | `query::queryByStudentId` | C |
| | 4.2 按姓名查询（模糊） | `query::queryByName` | C |
| | 4.3 按班级查询 | `query::queryByClass` | C |
| | 4.4 按考试查询 | `query::queryByExam` | C |
| 5 排序 | 5.1 按总分排序 | `query::sortStudentsByTotal` | C |
| | 5.2 按单科排序 | `query::sortStudentsBySubject` | C |
| | 5.3 按学号排序 | `query::sortStudentsById` | C |
| | 5.4 按姓名排序 | `query::sortStudentsByName` | C |
| 6 排名 | 6.1 单场考试总分排名 | `query::rankExam` | C |
| | 6.2 单场考试单科排名 | `query::rankExamBySubject` | C |
| 7 统计 | 7.1 总分统计 | `stats::calcExamStats` | D |
| | 7.2 单科统计 | `stats::calcSubjectStats` | D |
| 8 分析与图表 | 8.1 个人趋势 | `stats::calcStudentTrend` | D |
| | 8.2 班级趋势 | `stats::calcClassTrend` | D |
| | 8.3 学科强弱项 | `stats::findWeakSubjects` | D |
| | 8.4 进步/退步榜 | `stats::rankProgress` | D |
| | 8.5 导出趋势图 | `chart::exportTrendHtml` | D |
| | 8.6 导出雷达图 | `chart::exportRadarHtml` | D |
| 9 保存数据 | — | `fileio::saveAll`（由 main 或菜单触发） | B |
| 0 退出 | — | 退出菜单循环，`handleMenuChoice` 返回 `false` | C |

> 说明：第 7、8、9 项调用的函数属于 D 或 B，但**菜单这一层是 C 的**（`ui_menu.cpp` 中 `handleMenuChoice` 负责分发），因此菜单结构由 C 定稿并与 D、A 对齐。
>
> 排序 vs 排名（不重复）：**排序**改变链表物理顺序（`StudentList&`，非 const）；**排名**只读并输出名次表（`const StudentList&`，不动链表）。

---

## 二、菜单交互规范

- 主菜单用 `ui::readInt(prompt, 0, 9)` 读取选择，非法输入（非数字、越界）自动要求重新输入，不允许死循环。
- 子菜单用同样的方式读取，返回 0 时回到上一级。
- 每个业务操作完成后调用 `ui::pauseScreen()`，等用户按键再回到菜单。
- 文本输入（学号、姓名、班级、考试编号）用 `ui::readLine(prompt, allowEmpty)`；姓名/班级不允许空，学号不允许空。
- 成绩输入用 `ui::readInt` 或按需求输入，`-` 表示缺考/不考（由输入层处理成 `hasScore=false`）。

**输入格式校验规则**（所有输入与修改都必须通过，不符合一律提示「输入无效，请重新输入」并重新读取，不死循环）：

| 输入项 | 合法格式 | 非法示例 |
|---|---|---|
| 菜单选择 | 0～9 的整数 | `abc`、`-1`、`99` |
| 学号 | 8 位纯数字 | `abc`、`123`、`2023010A` |
| 姓名 | 非空，不含 `\|` 分隔符 | 空、`张\|三` |
| 班级 | 非空，不含 `\|` 分隔符 | 空、`计科\|2301` |
| 考试编号 | `E` + 数字（如 `E01`），非空 | `01`、`E`、`EAB` |
| 考试日期 | `YYYY-MM-DD` | `2026/04/20`、`4月20日` |
| 成绩 | 数字，且 `0 ≤ 分数 ≤ 该科满分`；`-` 表示缺考/不考 | `160`（超满分）、`abc` |

> 说明：以上格式为建议值，需与 B 的数据文件格式、A 的 `ui_input` 函数对齐，最终以全组确认为准。
>
> 实现说明（M2）：`ui::readInt/readLine` 只做「类型 + 非空 + 范围」基础校验；学号位数、考试编号、日期等**业务格式校验由 C 在 `ui_menu.cpp` 的匿名命名空间写辅助函数**（如 `readValidStudentId()`）循环读取直到合法。这些辅助函数不对外暴露。

---

## 三、函数清单（21 个）

### 1. 公共接口 `namespace query`（19 个，声明于 `service_query.h`）

**学生维护（3 个）**

| 函数 | 职责 | 关键校验 | 返回 |
|---|---|---|---|
| `addStudent` | 新增学生 | 学号不重复；姓名/班级非空 | `Ok / DupId / Invalid` |
| `removeStudent` | 删除学生及其全部成绩子链 | 学号存在 | `Ok / NotFound` |
| `updateStudent` | 修改姓名或班级 | 学号存在；新值非空 | `Ok / NotFound / Invalid` |

**成绩维护（3 个）**

| 函数 | 职责 | 关键校验 | 返回 |
|---|---|---|---|
| `addScore` | 新增某生某场九科成绩 | 学生/考试存在；该生该场无重复成绩；分数 ≤ 对应满分 | `Ok / NotFound / DupId / Invalid` |
| `updateScore` | 修改指定科目得分并重算总分（可改成缺考，见下方签名确认） | 学生/考试/该场成绩存在；科目下标有效且该场计入；`hasScore=true` 时分数有限、最多两位小数且 ≤ 满分 | `Ok / NotFound / Invalid` |
| `deleteScore` | 删除某生某场考试成绩 | 学生存在；该场成绩存在 | `Ok / NotFound` |

**`updateScore` 签名与语义（M2 经 A 确认，已加入 `service_query.h`）**

问题：原签名只有 `(int subject, double score)`，无法表达“把已录入成绩改成缺考”。确认后的签名：

```cpp
Result updateScore(StudentList& students,
                   const ExamList& exams,
                   const std::string& studentId,
                   const std::string& examId,
                   int subject,
                   double score,
                   bool hasScore = true);
```

| 情况 | 行为 |
|---|---|
| `hasScore = true` | 分数必须有限、最多两位小数、`0 ≤ score ≤ 该科满分`；写入分数并置 `hasScore[subject]=true`；有效零分正常计入 |
| `hasScore = false` | 忽略传入的 `score`，该科分数置 `0`、`hasScore[subject]=false`（改成缺考） |
| 科目下标越界 / 该场不考该科 | `Invalid` |
| 学生、考试或该场成绩记录不存在 | `NotFound` |
| 失败时 | 保留原数据不变 |
| 成功后 | 按“考试计入且有有效成绩”的科目重新计算总分 |

- 默认值 `= true` **只写在头文件声明**，`.cpp` 的定义写 `bool hasScore`（不重复默认值）。
- 菜单先读取、再调用：

```cpp
double score = 0.0;
bool hasScore = ui::readScore("请输入成绩：", fullScore, score);
Result result = query::updateScore(
    students, exams, studentId, examId, subject, score, hasScore);
```

**查询（4 个）**

| 函数 | 职责 | 关键校验 | 返回 |
|---|---|---|---|
| `queryByStudentId` | 按学号查询个人全部成绩 | 学号存在；无结果输出"未找到" | 输出结果，返回 `Ok / NotFound` |
| `queryByName` | 按姓名模糊查询 | 子串匹配（`name.find(kw)!=npos`）；无结果输出"未找到" | 输出结果 |
| `queryByClass` | 按班级查询全部学生成绩 | 班级存在；无结果输出"未找到" | 输出结果 |
| `queryByExam` | 按考试查询全部学生成绩 | 考试存在；无结果输出"未找到" | 输出结果 |

**排序（4 个）**

| 函数 | 职责 | 关键校验 | 返回 |
|---|---|---|---|
| `sortStudentsByTotal` | 按指定考试总分排序 | 考试存在；手写指针重排；升/降序 | `Ok / NotFound` |
| `sortStudentsBySubject` | 按指定考试指定科目排序 | 考试存在；科目有效；手写指针重排 | `Ok / NotFound / Invalid` |
| `sortStudentsById` | 按学号字典序排序 | 手写指针重排；升/降序 | `Ok` |
| `sortStudentsByName` | 按姓名字典序排序 | 手写指针重排；升/降序 | `Ok` |

**排名（2 个）**

| 函数 | 职责 | 关键校验 | 返回 |
|---|---|---|---|
| `rankExam` | 单场考试总分排名 | 同分并列；缺科标记"不参与总排名" | 输出排名（`void`） |
| `rankExamBySubject` | 单场考试指定科目排名 | 同分并列；该科缺考者不参与 | 输出排名（`void`） |

**考试维护（3 个）**

| 函数 | 职责 | 关键校验 | 返回 |
|---|---|---|---|
| `addExam` | 新增考试 | 考试编号不重复；九科满分有效（≥0） | `Ok / DupId / Invalid` |
| `removeExam` | 删除考试 | 已有成绩记录则拒绝删除 | `Ok / NotFound / Invalid` |
| `updateExam` | 修改考试 | 名称/日期可改；已有成绩时不允许缩小满分或改计入状态 | `Ok / NotFound / Invalid` |

### 2. 界面接口 `namespace ui`（2 个，声明于 `ui_menu.h`）

| 函数 | 职责 | 返回 |
|---|---|---|
| `showMainMenu` | 打印主菜单 | `void` |
| `handleMenuChoice` | 按选择分发到 `query::* / stats::* / chart::*` | `false` 表示退出 |

### 3. 内部辅助函数（放匿名命名空间，不对外）

- `computeTotal(const ScoreNode*)`：累加"有成绩科目"的得分，用于重算总分。
- `hasScoreOfExam(const StudentList&, const std::string& examId)`：判断某考试是否已有成绩记录（`removeExam`/`updateExam` 校验用）。
- 其他排序比较函数、并列名次辅助函数，按需放入 `namespace { ... }`。

### 4. 已否决 / 暂缓

- `updateStudentsByClass`（按班级批量修改）：评审否决，记入「后续优化」，不进入 M1 接口冻结。

---

## 四、成功 / 失败提示文案定稿

| 场景 | 提示文案 |
|---|---|
| 输入格式无效 | `❌ 输入无效，请重新输入` |
| 新增学生成功 | `✅ 学生 [张三] 新增成功` |
| 学号重复 | `❌ 学号 20230101 已存在，无法新增` |
| 输入非法（空值） | `❌ 姓名或班级不能为空` |
| 删除学生成功 | `✅ 已删除学生 20230101 及其全部成绩` |
| 学生不存在 | `❌ 未找到学号为 20230101 的学生` |
| 修改学生成功 | `✅ 学生信息已更新` |
| 新增考试成功 | `✅ 考试 E04 新增成功` |
| 考试编号重复 | `❌ 考试编号 E01 已存在` |
| 考试满分无效 | `❌ 满分设置无效` |
| 删除考试成功 | `✅ 已删除考试 E03` |
| 删除考试（有成绩） | `❌ 该考试已有成绩记录，无法删除` |
| 修改考试（有成绩时改满分） | `❌ 该考试已有成绩，不允许修改满分或计入状态` |
| 新增成绩成功 | `✅ 已新增 张三 的 E01 考试成绩` |
| 该场已有成绩 | `❌ 该生该场考试已有成绩，无法重复新增` |
| 分数越界 | `❌ 成绩超出满分范围，输入无效` |
| 缺科提示 | `- 表示缺考/不考，该科不计入总分` |
| 查询无结果 | `未找到匹配的记录` |
| 删除成绩成功 | `✅ 已删除该场考试成绩` |
| 排序成功 | `✅ 排序完成（升序/降序）` |
| 排名并列 | `第 3 名（并列）` |
| 缺科不参与排名 | `成绩不完整，不参与总排名` |

> 提示统一格式：成功用 `✅`，失败用 `❌`，查询无结果按作业要求输出"未找到"。具体文案可在 M2 实现时微调，但"未找到"四字必须出现。

---

## 五、与其它模块的边界（遵守 AI 说明第 3.10/3.11 节）

- `service_query.cpp` 只 include：`service_query.h`、`ui_input.h`、`list.h`、`model.h`。
- `ui_menu.cpp` 只 include：`ui_menu.h`、`service.h`、`ui_input.h`、`chart.h`。
- `query::*` 不直接读写数据文件，只在内存链表上操作。
- 不修改 A 的 `model.h / list.h / ui_input.h`，不实现 D 的统计、B 的文件读写。
