# 学生成绩管理系统 —— 菜单、函数清单与提示文案（C 张梓玥 · M2 修订版）

> 负责模块：查询、增删改、手写排序、排名、菜单、输入交互、测试用例。
> 负责文件：`include/service_query.h`、`src/service_query.cpp`、`include/ui_menu.h`、`src/ui_menu.cpp`。
> 本版在 M1 冻结稿基础上按 M2 实现修订：**编号校验规则与 B 的数据规范对齐**（旧表里「学号 8 位」「考试编号必须 `E`+数字」都是错的），补 M2 新增六个函数的完整签名与语义，提示文案全部改为代码里的真实字符串，并标注每项的 M2/M3 状态。改动公共接口需先经组长 A 确认。

---

## 一、菜单结构（M2 现状）

主菜单在数据加载完成后反复显示，直到选择「退出」。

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
请选择功能：
```

| 主菜单项 | 子菜单项 | 调用函数 | 模块 | M2 状态 |
|---|---|---|---|---|
| 1 学生信息管理 | 1.1 新增 / 1.2 删除 / 1.3 修改 | `query::addStudent` / `removeStudent` / `updateStudent` | C | 已实现 |
| 2 考试信息管理 | 2.1 新增 / 2.2 删除 / 2.3 修改 | `query::addExam` / `removeExam` / `updateExam` | C | 已实现 |
| 3 成绩信息管理 | 3.1 新增 / 3.2 修改 / 3.3 删除 | `query::addScore` / `updateScore` / `deleteScore` | C | 已实现 |
| 4 查询 | 4.1 按学号 / 4.2 按姓名（模糊）/ 4.3 按班级 / 4.4 按考试 | `query::queryByStudentId` / `queryByName` / `queryByClass` / `queryByExam` | C | 已实现 |
| 5 排序 | 5.1 按总分 / 5.2 按单科 / 5.3 按学号 / 5.4 按姓名 | `query::sortStudentsByTotal` / `sortStudentsBySubject` / `sortStudentsById` / `sortStudentsByName` | C | 已实现 |
| 6 排名 | 6.1 单场总分排名 / 6.2 单场单科排名 | `query::rankExam` / `rankExamBySubject` | C | 已实现 |
| 7 统计 | 7.1 总分统计 / 7.2 单科统计 | `stats::calcExamStats` / `calcSubjectStats` | D 计算 + C 菜单 | 已接入（含单科最高/最低/五档） |
| 8 分析与图表 | 8.1 个人趋势 / 8.2 班级趋势 / 8.3 学科强弱项 / 8.4 进步与退步榜 / 8.5 导出趋势图 / 8.6 导出雷达图（个人/班级/对比） | `stats::calcStudentTrend` / `calcClassTrend` / `calcSubjectStats` / `calcStudentSubjectRates` / `calcClassSubjectRates` / `findWeakSubjects` / `rankProgress`、`chart::exportTrendHtml` / `exportRadarHtml`（单组与双组重载） | D 计算 + C 菜单 | **M3 全部接入** |
| 9 保存数据 | — | `fileio::saveAll`，由 `main.cpp` 处理 | B / A | 已实现（`handleMenuChoice` 不处理 9） |
| 0 退出 | — | `main.cpp` 的菜单循环 `break` | A | 已实现（`handleMenuChoice` 不处理 0） |

> 说明：第 7、8、9 项的函数属于 D 或 B，但**菜单这一层是 C 的**（`ui_menu.cpp` 中的分发），因此菜单结构由 C 定稿并与 D、A 对齐。
>
> **排序 vs 排名（不重复）**：**排序**改变链表物理顺序（`StudentList&`，非 const，内部调用 A 的 `StudentList::sort` 稳定插入排序）；**排名**只读、不动链表（`const StudentList&`），用临时指针数组 + 手写插入排序，输出名次表。
>
> `handleMenuChoice(choice, exams, students)` 只分发 1~8，**当前始终返回 `true`**（M1 文档里写的「返回 `false` 表示退出」没有实现，退出由 `main.cpp` 的 `choice == 0` 决定；如需改回由菜单控制退出，需与 A 对齐后修改）。

---

## 二、菜单交互规范（与实现一致）

| 场景 | 使用的函数 | 行为 |
|---|---|---|
| 主菜单/子菜单选项 | `ui::readInt(prompt, min, max)` | 非整数、越界都重新提问，提示 `输入无效，请输入 min 到 max 之间的整数。`，不死循环 |
| 文本输入 | `ui::readLine(prompt, false)` | 空输入提示 `输入不能为空，请重新输入。`；`readLine` 会先 trim 首尾空白 |
| 成绩输入 | `ui::readScore(prompt, fullScore, score)` | **返回 `true` = 有效成绩（含有效零分），返回 `false` = 输入 `-` 缺考且 `score` 置 0** |
| 格式校验 | `ui_menu.cpp` 匿名命名空间的 `readValidStudentId` / `readValidText` / `readValidExamId` / `readValidDate` / `readExamConfig` | 不合法时打印 `❌ 输入无效，请重新输入` 再读，直到合法 |
| 操作结束 | `ui::pauseScreen()` | 打印 `按回车键继续...`，读一行（允许空行） |
| 输入流结束 | `ui::InputEnded`（异常） | 不在菜单里捕获，交给 `main.cpp` 的 `catch` 走退出保存流程 |
| 一律「先读完全部输入、再执行修改」 | — | 任何一项输入非法都不会留下半条数据（`c-menu` 测试已断言） |

**两层校验分工**：`ui::readInt/readLine/readScore` 只做「类型 + 非空 + 范围」基础校验；**学号位数与字符集、考试编号、日期真实性、文本禁用字符等业务格式由 `ui_menu.cpp` 的 `readValid*` 循环校验，同时 `service_query.cpp` 的业务函数内部再校验一遍**，因此绕过菜单直接调用也不会写入不可保存的数据。姓名/班级/考试名称的「首尾不含空白」在菜单层由 `ui::readLine` 的 trim 保证，在业务层由 `isValidText` 再查一次（`front()/back()` 为空格或制表符即 `Invalid`）。

---

## 三、输入格式校验规则（与 B 的数据规范一致，M2 修订）

不符合一律提示「❌ 输入无效，请重新输入」并重新读取，不允许死循环、不允许非法数据进入内存。

| 输入项 | 合法格式 | 非法示例 |
|---|---|---|
| 菜单选择 | 主菜单 `0`~`9`；子菜单按各级声明的范围 | `abc`、`-1`、`99` |
| 学号 | **1~20 位纯数字**，允许前导零，前导零原样保留（`7`、`123`、`20230101`、`00000006` 都合法） | 空、`abc`、`2023010a`、`2023 0101`、21 位数字 |
| 姓名 / 班级 / 考试名称 | 非空；不含 `\|`；不含控制字符（`< 32`、`127`）；首尾不含空白 | 空、`张\|三`、` 张三`、`张\n三` |
| 考试编号 | **1~20 位字母、数字或下划线**，大小写敏感（`E01`、`01`、`e_1` 都合法） | 空、`E-01`、`E 01`、21 位 |
| 考试日期 | 真实公历 `YYYY-MM-DD`：月份 1~12、日按大小月、**闰年二月 29 天**（`2024-02-29`、`2000-02-29` 合法；`2025-02-29`、`1900-02-29` 非法） | `2026/04/20`、`2026-4-20`、`20260420`、`2026-04-31`、`2026-13-01`、`2026-05-00` |
| 考试满分（九科） | 计入科目：`(0, 1000]` 且最多两位小数；不考科目必须为 `0`；**至少一科计入**；菜单里不考填 `-` | `-1`、`0`（计入时）、`1000.01`、`100.125`、九科全 `-`、不考科目却填 `50` |
| 成绩 | `0 ≤ 分数 ≤ 该科满分`，最多两位小数；`-` 表示缺考 | `160`（超满分）、`80.123`、`abc`、负分 |
| 成绩（不考科目） | 该场不考则该科不读、不写，`hasScore=false` | 直接调用 `addScore` 给不考科目分数 → `Invalid` |

> 旧版本表里的「学号 8 位纯数字」「考试编号 `E` + 数字（如 `E01`）」已废止：前者与 B 的 1~20 位规则冲突，后者与 B 的字母数字下划线规则冲突（`01` 是合法编号，测试里已作为「旧预期纠正」断言）。

---

## 四、函数清单（21 个公共函数）

### 1. 公共接口 `namespace query`（19 个，声明于 `include/service_query.h`）

**学生维护（3 个）**

| 函数 | 职责 | 关键校验 | 返回 |
|---|---|---|---|
| `addStudent` | 新增学生 | 学号 1~20 位纯数字；姓名/班级合法文本；学号不重复 | `Ok / DupId / Invalid` |
| `removeStudent` | 删除学生及其全部成绩子链 | 学号存在（用 A 的 `StudentList::remove` 释放子链） | `Ok / NotFound` |
| `updateStudent` | 修改姓名与班级 | 学号存在；新姓名/新班级合法文本 | `Ok / NotFound / Invalid` |

**成绩维护（3 个）**

| 函数 | 职责 | 关键校验 | 返回 |
|---|---|---|---|
| `addScore` | 新增某生某场九科成绩 | 学生与考试存在；该生该场无重复记录；`hasScore[i]=true` 时该科必须计入、分数有限、`0 ≤ score ≤ fullScore[i]`、最多两位小数；缺考槽位分数忽略并归零 | `Ok / NotFound / DupId / Invalid` |
| `updateScore` | 修改指定科目得分并重算总分（可改成缺考） | 学生/考试/该场成绩记录存在；科目下标有效且该场计入；`hasScore=true` 时分数有限、`0 ≤ score ≤ fullScore[subject]`、最多两位小数 | `Ok / NotFound / Invalid` |
| `deleteScore` | 删除某生某场成绩 | 学生存在；该场成绩记录存在 | `Ok / NotFound` |

**`updateScore` 签名与语义（M2 经 A 确认）**

```cpp
Result updateScore(StudentList& students,
                   const ExamList& exams,
                   const std::string& studentId,
                   const std::string& examId,
                   int subject,                 // 0~8，取 SubjectIndex
                   double score,
                   bool hasScore = true);       // 默认值只写在头文件
```

| 情况 | 行为 |
|---|---|
| `hasScore = true` | 分数必须有限、最多两位小数、`0 ≤ score ≤ 该科满分`；写入分数并置 `hasScore[subject]=true`；有效零分正常计入 |
| `hasScore = false` | 忽略传入的 `score`，该科分数置 `0`、`hasScore[subject]=false`（改成缺考） |
| 科目下标越界 / 该场不考该科 | `Invalid` |
| 学生、考试或该场成绩记录不存在 | `NotFound` |
| 失败时 | 保留原分数、标记与总分不变（测试逐字段快照对比） |
| 成功后 | 按「考试计入且有有效成绩」的科目重新计算总分 |

菜单里先读、再调用：

```cpp
double score = 0.0;
const bool hasScore = ui::readScore("请输入成绩（- 表示缺考）：", fullScore, score);
Result result = query::updateScore(students, exams, studentId, examId, subject, score, hasScore);
```

**查询（4 个）**

| 函数 | 职责 | 关键校验 | 返回 |
|---|---|---|---|
| `queryByStudentId` | 按学号查询个人全部成绩 | 学号存在；无记录时输出 `该生该场暂无成绩记录。`；查不到输出 `未找到` | `Ok / NotFound` |
| `queryByName` | 按姓名模糊查询 | 子串匹配 `name.find(kw) != npos`，多个同名全部输出；无结果输出 `未找到` | `Ok / NotFound` |
| `queryByClass` | 按班级查询 | 班级完全相等；无结果输出 `未找到` | `Ok / NotFound` |
| `queryByExam` | 按考试查询**只展示该场** | 考试不存在输出 `未找到考试 <id>`；考试存在但无人有记录输出 `未找到`；每名学生只打印一次 | `Ok / NotFound` |

**排序（4 个，全部调用 A 的 `StudentList::sort`，稳定插入排序、只重排指针）**

| 函数 | 职责 | 关键校验与规则 | 返回 |
|---|---|---|---|
| `sortStudentsByTotal` | 按指定考试总分排序 | 考试存在；**有成绩记录者排前、无记录者排最后（保持原序）**；同分保持原相对顺序 | `Ok / NotFound` |
| `sortStudentsBySubject` | 按指定考试指定科目排序 | 考试存在；科目下标有效且 `exam->included[subject]`；**该科有有效成绩者排前，缺考/不考者排后** | `Ok / NotFound / Invalid` |
| `sortStudentsById` | 按学号字典序排序 | 比较器严格弱序，同值返回 `false` | `Ok` |
| `sortStudentsByName` | 按姓名字典序排序 | 按 `std::string` 字节序（UTF-8 中文即码位序） | `Ok` |

**排名（2 个，只读 `const StudentList&`，不改变链表顺序）**

| 函数 | 职责 | 关键校验与规则 | 返回 |
|---|---|---|---|
| `rankExam` | 单场考试总分排名 | 考试不存在输出 `未找到考试 <id>`；**只纳入该场全部计入科目都有有效成绩者（完整零分参与）**；同分并列跳号 1,2,2,4；不参与者单独列出 | `void`（输出） |
| `rankExamBySubject` | 单场考试指定科目排名 | 考试不存在 / 科目越界（输出 `输入无效`）/ 该场不考该科（输出 `该场考试不考 <科目>`）；只纳入该科有有效成绩者；同分并列跳号 | `void`（输出） |

**考试维护（3 个，M2 新增）**

```cpp
Result addExam(ExamList& exams,
               const std::string& id,
               const std::string& name,
               const std::string& date,
               const double fullScores[SUBJECT_COUNT],
               const bool included[SUBJECT_COUNT]);

Result removeExam(ExamList& exams,
                  const StudentList& students,      // 需要学生数据判断是否被引用
                  const std::string& id);

Result updateExam(ExamList& exams,
                  const StudentList& students,      // 需要学生数据判断是否被引用
                  const std::string& id,
                  const std::string& newName,
                  const std::string& newDate,
                  const double fullScores[SUBJECT_COUNT],
                  const bool included[SUBJECT_COUNT]);
```

| 函数 | 职责 | 关键校验与语义 | 返回 |
|---|---|---|---|
| `addExam` | 新增考试 | 编号 1~20 位字母数字下划线；名称合法文本；日期真实公历（含闰年）；九科配置合法（至少一科计入、计入满分 `(0,1000]` 且最多两位小数、不考科目满分为 0）；编号不重复 | `Ok / DupId / Invalid` |
| `removeExam` | 删除考试 | 考试不存在 → `NotFound`；**任何学生持有该场成绩记录（含全缺考记录）→ 拒绝，返回 `Invalid`**；无成绩才允许删除 | `Ok / NotFound / Invalid` |
| `updateExam` | 修改考试 | 考试不存在 → `NotFound`；非法名称/日期/配置 → `Invalid` 且原考试不变；**已有成绩时允许改名称、改日期、增加满分，拒绝缩小满分或改变计入状态**；无成绩时可自由修改合法配置 | `Ok / NotFound / Invalid` |

> 更新是「全部校验通过后一次写入」：失败时原考试的 `name / date / fullScore / included` 都不变。增加满分后 D 以新满分计算得分率，已有原始得分与总分保持不变（测试已断言）。

### 2. 界面接口 `namespace ui`（2 个，声明于 `include/ui_menu.h`）

| 函数 | 职责 | 返回 |
|---|---|---|
| `showMainMenu()` | 打印主菜单 | `void` |
| `handleMenuChoice(int choice, ExamList& exams, StudentList& students)` | 按选择分发到 1~8 号子菜单 | 当前始终返回 `true`（见第一节说明） |

### 3. 内部辅助函数（都在匿名命名空间，不对外暴露）

`service_query.cpp`：`printStudent`、`printStudentExam`、`computeTotal`、`isValidStudentId`、`isValidText`、`isValidExamId`、`isValidDate`、`isValidExamConfig`、`hasScoreOfExam`、`isCompleteForTotal`、`scoreEquals`（`std::round(x*100)` 两位小数容差比较，用于并列判定）、`totalOf`、`subjectOf`、`hasSubjectScore`。

`ui_menu.cpp`：`isDigitChar`、`isValidStudentId`、`isValidExamId`、`isValidText`、`isValidDate`、`readValidStudentId`、`readValidText`、`readValidExamId`、`readValidDate`、`readExamConfig`、`readAscending`、`readSubject`、`printStudentOrder`，以及 7 个子菜单函数 `menuStudent / menuExam / menuScore / menuQuery / menuSort / menuRank / menuStat`。

### 4. 已否决 / 暂缓

- `updateStudentsByClass`（按班级批量修改）：评审否决，记入「后续优化」，不进入公共接口。

---

## 五、成功 / 失败提示文案（按 `src/ui_menu.cpp`、`src/service_query.cpp` 实际字符串）

| 场景 | 实际文案 |
|---|---|
| 格式校验失败 | `❌ 输入无效，请重新输入` |
| 菜单选项非法（`ui_input`） | `输入无效，请输入 0 到 9 之间的整数。` |
| 成绩非法（`ui_input`） | `输入无效，请输入 0 到 150 的成绩（最多两位小数），或输入 - 表示缺考。` |
| 空输入（`ui_input`） | `输入不能为空，请重新输入。` |
| 新增学生成功 | `✅ 学生 [周九] 新增成功` |
| 学号重复 | ` 学号 20230101❌ 已存在` |
| 姓名或班级为空 | `❌ 姓名或班级不能为空` |
| 删除学生 | `✅ 删除成功` / `❌ 未找到` |
| 修改学生 | `✅ 修改成功` / `❌ 未找到` / `❌ 输入无效` |
| 新增成绩成功 | `✅ 已新增 20230102 的 E02 考试成绩` |
| 该场已有成绩 | `❌ 该生该场考试已有成绩，无法重复新增` |
| 学生或考试不存在（新增成绩） | `❌ 未找到学生或考试` |
| 分数越界（新增成绩） | `❌ 输入无效（分数超出满分）` |
| 修改成绩成功 | `✅ 成绩已更新` |
| 修改成绩失败 | `❌ 未找到该学生或该场成绩记录` / `❌ 输入无效` |
| 修改成绩选到不考科目 | `❌ 该场考试不考 物理` |
| 删除成绩 | `✅ 已删除该场考试成绩` / `❌ 未找到该学生或该场成绩记录` |
| 新增考试成功 | `✅ 考试 E04 新增成功` |
| 考试编号重复 | `❌ 考试编号 E04 已存在` |
| 考试配置/日期非法 | `❌ 输入无效（日期或九科配置不合法）` |
| 删除考试 | `✅ 已删除考试 E04` / `❌ 未找到考试 E04` / `❌ 该考试已有成绩记录，无法删除` |
| 修改考试 | `✅ 考试信息已更新` / `❌ 未找到考试 E04` / `❌ 该考试已有成绩，不允许缩小满分或修改计入状态`；修改前显示 `当前考试：期中考试 \| 2026-04-20` |
| 排序 | `✅ 排序完成` + 逐行 `  1. 20230103  王五`；失败 `❌ 未找到考试 E04` / `❌ 科目无效，或该场考试不考这一科` |
| 查询无结果 | `未找到`（`queryByStudentId/ByName/ByClass`、`queryByExam` 无人有记录） |
| 考试不存在（查询/排名） | `未找到考试 E99` |
| 按考试查询缺科 | `总分=670（缺科，为已录入科目合计）`，不考科目输出 `物理=不考`，缺考输出 `数学=-` |
| 无成绩学生 | `该生该场暂无成绩记录。` |
| 排名并列 | `第 2 名  00000006  林八  总分=899（并列）` |
| 缺科不参与排名 | `成绩不完整，不参与总排名：` 后逐行列出，单科为 `<科目> 缺考/无成绩，不参与单科排名：` |
| 排名无有效成绩 | `暂无有效成绩` |
| 单科排名非法科目 | `输入无效` / `该场考试不考 物理` |
| 统计有效人数为 0 | `该场考试暂无有效成绩（有效人数 0）` |
| 总分统计表头 | `=== E01 总分统计 ===`、`有效人数：`、`平均分：`、`最高分：`、`最低分：`、`及格率：75%`、`分数段分布（<60% / 60~70% / 70~80% / 80~90% / >=90%）：` |
| 单科统计行 | `语文：有效人数=5  平均=97.2  最高=150  最低=0  满分=150  得分率=80%  及格率=80%` |
| 菜单 8 子菜单标题 | `--- 分析与图表 ---`（6 项 + `0. 返回上级`） |
| 个人/班级趋势表头 | `=== 20230101 总分 成绩趋势（按考试日期升序）===`、`考试编号  考试名称  日期  得分  得分率  名次`；无数据行 `无数据`，无排名显示 `无排名` |
| 强弱项表头 | `=== E01 全体 九科强弱项（强项>=90%、弱项<60%）===`；每行 `语文：有效人数=5  平均=97.2  满分=150  得分率=64.8%  状态=普通`，状态取 `强项 / 普通 / 弱项 / 无数据`；`弱项（得分率<60%）共 0 科` |
| 进步退步榜 | 由 D 的 `stats::rankProgress` 直接输出：`进步榜：E01 -> E02` + 表头 + 每生一行 + `汇总：前进 1 人，后退 0 人，持平 2 人。` |
| 导出成功 | `✅ 趋势图已导出：out/trend.html（3 个考试数据点，可直接用浏览器离线打开）` / `✅ 雷达图已导出：out/radar.html（E01，20230101，可用浏览器离线打开）` |
| 导出失败 | `❌ 导出失败，请检查目录是否存在、是否可写，以及所选对象是否有有效数据` / `❌ 导出失败：该生该场没有可用成绩，或目录不存在、不可写` |
| 对比雷达导出成功 | `✅ 对比雷达图已导出：out/radar-compare.html（E01，20230101 张三 vs 计科2301，可用浏览器离线打开）` |
| 未知主菜单项 | `无效选择。` |

> 约定：成功用 `✅`，失败用 `❌`，查询无结果必须出现「未找到」四字。比例一律从 0~1 换算成百分数显示。

---

## 六、与其它模块的边界（遵守 AI 说明第 3.10/3.11 节）

- `service_query.cpp` 实际 include：`service_query.h`、`<cmath>`、`<iomanip>`、`<iostream>`、`<string>`（`list.h`/`model.h` 经 `service_query.h` 传递引入）。**已移除 `bits/stdc++.h`**。
- `ui_menu.cpp` 实际 include：`ui_menu.h`、`<cmath>`、`<iomanip>`、`<iostream>`、`<string>`、`chart.h`、`service.h`、`ui_input.h`。
- `query::*` 不直接读写数据文件，只在内存链表上操作；文件读写只经 B 的 `fileio::*`。
- 不修改 A 的 `model.h / list.h / ui_input.h`，不实现 D 的统计、B 的文件读写。
- 排序调用 A 的 `StudentList::sort`，不自己改结点指针；排名不改链表（用 `new const StudentNode*[n]` + 手写插入排序 + `delete[]`）。

---

## 七、变更记录（M1 → M2）

| 项 | M1 冻结稿 | M2 现状 |
|---|---|---|
| 学号规则 | 「8 位纯数字」 | **1~20 位纯数字**，前导零保留（与 B 一致） |
| 考试编号规则 | 「`E` + 数字」 | **1~20 位字母、数字、下划线**（`01`、`e_1` 合法） |
| `addExam` 满分校验 | 「九科满分有效（≥0）」 | **至少一科计入**；计入满分 `(0,1000]` 且最多两位小数；不考科目满分必须为 0 |
| `updateScore` | 3 参数 | **7 参数**，新增 `bool hasScore = true`，可改成缺考 |
| 缺考处理 | 「`-` 表示缺考/不考（由输入层处理成 `hasScore=false`）」 | `ui::readScore` 返回 `bool`；业务函数把缺考槽位分数**强制归零**并置 `hasScore=false`，总分只累计「计入且有有效成绩」 |
| `handleMenuChoice` | 「返回 `false` 表示退出」 | 只分发 1~8，当前始终返回 `true`，退出由 `main.cpp` 判断 |
| 函数清单 | 19 个 `query::` 中 9 个待实现 | 19 个**全部已实现**；新增的考试维护 3 个、排序 2 个、排名 1 个已进头文件 |
| 菜单 8 | 「8.1~8.6 六项」 | 子菜单未展开，`handleMenuChoice` 输出 M3 阶段提示 |
| 提示文案 | 草案 | 按实际字符串重新列表（第五节） |
| 测试 | 用例表 50 条 | 用例表 C-01~C-102，另加 3 个可重复 C++ 测试程序（487 项断言，全部通过） |

---

## 八、与 A 待确认的一处差异

M1 分工计划里把 `service.h` / `ui.h` 列为 A 的汇总头；实际当前仓库里存在 `include/service.h`（`#include "service_query.h"` + `"service_stat.h"`），`ui_menu.cpp` 也依赖它。C 的两个文件名与 `AI开发说明` 一致（`service_query.h/.cpp`、`ui_menu.h/.cpp`），未新增或改名任何文件，请 A 在最终验收时确认这处命名口径。
