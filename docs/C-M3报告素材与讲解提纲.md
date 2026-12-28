# C 的报告素材与个人讲解提纲

负责人：C 张梓玥（学号 26123341）　负责：查询、增删改、手写排序、排名、菜单、输入交互、测试与汇总
对应文件：`include/service_query.h`、`src/service_query.cpp`、`include/ui_menu.h`、`src/ui_menu.cpp`、`tests/c-m2/*`、`tools/test-c-m2.ps1`、C 的各篇文档

---

## 1. 我的函数清单（19 个业务 + 2 个界面）

| 分组 | 函数 | 参数要点 | 返回 |
|---|---|---|---|
| 学生维护 | `addStudent` / `removeStudent` / `updateStudent` | 学号 1~20 位纯数字；姓名班级合法文本 | `Ok / DupId / NotFound / Invalid` |
| 成绩维护 | `addScore`（九科数组 + `hasScore` 数组）、`updateScore`（7 参数，第 7 个 `bool hasScore = true` 只在头文件给默认值）、`deleteScore` | 只有「计入且 `hasScore`」的科目计入总分 | `Ok / NotFound / DupId / Invalid` |
| 查询 | `queryByStudentId` / `queryByName` / `queryByClass` / `queryByExam` | 全部 `const StudentList&`，只读；`queryByExam` 只打印该场 | `Ok / NotFound` |
| 排序 | `sortStudentsByTotal` / `BySubject` / `ById` / `ByName` | 非 const，内部调用 A 的 `StudentList::sort(比较器)` | `Ok / NotFound / Invalid` |
| 排名 | `rankExam` / `rankExamBySubject` | `void`，只读不动链表，自己开临时指针数组 | `void` |
| 考试维护 | `addExam` / `removeExam(exams, students, id)` / `updateExam(exams, students, …)` | 删除与修改要拿 `students` 判断是否被成绩引用 | `Ok / DupId / NotFound / Invalid` |
| 界面 | `ui::showMainMenu`、`ui::handleMenuChoice` | 按选择分发 1~8；0 退出与 9 保存由 `main.cpp` 处理 | `void` / `bool` |

**内部辅助函数（匿名命名空间，不对外）**：`printStudent`、`printStudentExam`、`computeTotal`、`isValidStudentId`、`isValidText`、`isValidExamId`、`isValidDate`、`isValidExamConfig`、`hasScoreOfExam`、`isCompleteForTotal`、`scoreEquals`、`totalOf`、`subjectOf`、`hasSubjectScore`；菜单侧的 `readValid*`、`readExamConfig`、`readAscending`、`readSubject`、`printStudentOrder`、`menuStudent/menuExam/menuScore/menuQuery/menuSort/menuRank/menuStat/menuAnalysis`。

---

## 2. 三个值得讲的设计点

### 2.1 排序不自己动指针，排名完全只读

- 排序：调用 A 的 `StudentList::sort(comesBefore)`，比较器只读结点，返回严格弱序。`sortStudentsByTotal` 的比较器先比「有没有该场记录」，再比总分；`sortStudentsBySubject` 先比「该科有没有有效成绩」——**没有有效排序值的一律排最后，同值稳定**（比较器相等时返回 `false`）。
- 排名：不能改链表顺序（用户可能在排序结果上直接看排名），所以用 `new const StudentNode*[n]` 临时数组 + 手写插入排序 + `delete[]`，输出完链表原封不动。测试里有 `排名：总分排名不改变链表顺序` 这样的断言。

### 2.2 三套「人群」口径，不能混

| 用途 | 纳入谁 |
|---|---|
| 总分排名 / 总分排序 / 总分趋势 | 该场**所有计入科目都有有效成绩**者；**完整零分也算** |
| 单科排名 / 单科排序 | 该科计入且 `hasScore` 为真者 |
| 总分统计（D） | 与总排名同一人群 |

判断函数是 `isCompleteForTotal(student, exam)`，因此「全缺考」的记录存在但**不进入**总分排名（会在「成绩不完整，不参与总排名」里单独列出）。

### 2.3 同分并列与跳号

`scoreEquals(a,b)` 用 `std::round(x*100)` 比到分（两位数），避免浮点误差；排名循环里
`tie = i > 0 && scoreEquals(cur, prev)`，`if (i > 0 && !tie) rank = i + 1;`
→ 得到 **1、2、2、4** 的跳号。测试覆盖 899 同分（两人）与 750.75 同分（三人→1、1、1、4）。

---

## 3. 菜单与特色功能的调用关系

```text
main.cpp 菜单循环
  └─ ui::handleMenuChoice(1~8)
       ├─ 1 menuStudent  → query::addStudent/removeStudent/updateStudent
       ├─ 2 menuExam     → query::addExam/removeExam/updateExam
       ├─ 3 menuScore    → query::addScore/updateScore/deleteScore（readScore 的 bool 作 hasScore）
       ├─ 4 menuQuery    → query::queryByStudentId/queryByName/queryByClass/queryByExam
       ├─ 5 menuSort     → query::sortStudentsBy*（排序后 printStudentOrder 显示结果）
       ├─ 6 menuRank     → query::rankExam/rankExamBySubject
       ├─ 7 menuStat     → stats::calcExamStats / calcSubjectStats（比例 ×100 显示百分数）
       └─ 8 menuAnalysis → 8.1 stats::calcStudentTrend
                           8.2 stats::calcClassTrend
                           8.3 stats::calcSubjectStats + findWeakSubjects（全体）
                              ／stats::calcClassSubjectRates（班级）／stats::calcStudentSubjectRates（个人）
                           8.4 stats::rankProgress（D 直接打印整表）
                           8.5 chart::exportTrendHtml
                           8.6 chart::exportRadarHtml（单组：个人 / 班级；双组：个人与所属班级同场对比）
```

输入全部走 `ui::readInt / readLine / readScore`，`ui::InputEnded` 不捕获、交给 `main.cpp` 统一退出；**每项操作先收集完所有输入再修改**，所以中途输入结束不会留下半条数据（`输入结束：成绩未录完时不写入记录` 就是在断言这件事）。

---

## 4. 真实调试案例（可直接讲）

| 案例 | 现象 | 原因 | 修复与回归 |
|---|---|---|---|
| `queryByExam` 重复打印 | 按考试查询时 20230102 打印 3 次、20230104 打印 2 次 | 外层遍历学生、内层又遍历该生成绩并再次打印 | 每名学生只做一次 `scores.find(examId)`；断言 `查询：按考试每个有记录的学生只出现一次` |
| 考试不存在双提示 | 输出两行「未找到」 | `if (exam == nullptr) { 打印 }` 后少了 `return` | 立即 `return Result::NotFound`；断言 `查询：考试不存在只提示一次` |
| `updateScore` 小数检查方向写反 | 恰好两位小数反而被判非法 | `fabs(score*100-round(...)) == 0` 当成了非法条件 | 改为 `> 1e-6` 才算超过两位；断言 `修改成绩：小数总分 881.25` |
| `menuScore` 选项 2 不可达 | 点修改成绩直接回菜单 | 漏了空格写成 `case2:` 标签 | 改为 `case 2:`，并用脚本化菜单测试验证 4 条修改路径 |
| 菜单里不考科目反而被问成绩 | 计入科目没问、不考科目在问 | `if (included[i]) continue;` 条件写反 | 改 `if (!included[i]) continue;`；断言 `成绩菜单：不考科目物理不被询问` |
| 菜单 8 变成子菜单后可达性测试失败（M3） | `FAIL: 菜单：脚本输入正常结束` | 旧脚本 `8\n` 之后直接回主菜单，现在要多一个 `0` 返回 | 脚本改 `8\n0\n`，断言改成「进入分析与图表子菜单」 |

---

## 5. 我的测试与证据

| 测试 | 规模 | 覆盖 |
|---|---|---|
| `tests/c-m2/c-m2.cpp` | **318** 项 | 学生/考试/成绩增删改、四类查询、排序、排名、小数同分、空链单结点 |
| `tests/c-m2/c-menu.cpp` | **153** 项 | 菜单 1~8（含 M3 分析与图表 44 项）、非法输入循环重问、连续操作、输入中途结束、统计显示、趋势图/雷达图/双组对比导出落盘 |
| `tests/c-m2/c-integration.cpp` | **60** 项 | 专用数据加载 → 修改 → 保存 → 重启一致（含无成绩考试 E04 可删可改、仅全缺考 E05 拒删） |
| `tests/c-m2/c-data/*` | — | 专用数据：E01/E02/E04（无成绩）/E05（仅全缺考） |
| `tools/test-c-m2.ps1` | — | 一键编译并依次运行上面三个测试 |
| 合计 | **531** 项断言，0 失败 | 另有 A 的 `a-m2` 85 项通过 |

复跑命令（Windows）：

```powershell
powershell -ExecutionPolicy Bypass -File tools\test-c-m2.ps1
```

---

## 6. 我的贡献与 AI 使用说明

- **本人实际完成**：19 个业务函数、8 个子菜单与输入校验、手写排序调用与排名指针数组、M2/M3 两轮修复、三套可重复 C++ 测试与专用数据，以及 6 篇 C 文档（测试用例表、菜单与函数清单、M2 测试执行记录、M2 开发记录、M3 开发记录、M3 报告素材）。
- **AI 参与**：AI 参与了部分代码与文档的初稿整理，以及 Allman 风格统一脚本的编写；**所有改动我都逐条复核过**：代码统一后用「去掉注释与空白、去掉花括号后的记号流逐字节比对」验证只改了排版，并跑完整回归（318/153/60 + A 的 85）。
- **我的判断点**：缺考与不考的区分、完整零分参与排名、同分跳号、失败不修改、测试数据与 B 的格式规则对齐（学号 `123`、考试编号 `01` 合法）。

---

## 7. 个人视频讲解顺序（建议 4~6 分钟）

1. 打开 `docs/C-菜单及函数清单、正误输入提示.md`，讲菜单结构 1~8 与输入格式规则（30 秒）。
2. 讲 `src/service_query.cpp` 的 `isCompleteForTotal` + `sortStudentsByTotal` 比较器（总排名/总排序人群口径）（1 分钟）。
3. 讲 `rankExam` 的指针数组与 `tie/rank` 跳号（1-2-2-4）（1 分钟）。
4. 讲 `updateScore` 七参数与「失败不修改、成功重算总分」（1 分钟）。
5. 现场跑 `tools\test-c-m2.ps1`，给三行汇总输出（30 秒）。
6. 现场演示菜单 8：个人趋势 → 强弱项 → 导出趋势图 → 打开 HTML（1 分钟）。
7. 讲两个真实 bug（`queryByExam` 重复打印、`case2:` 缺空格）与怎么被测试抓到（1 分钟）。

---

## 8. 交给 A 的待办

1. ~~8.3 班级/个人与 8.6 单组雷达的临时桥接~~ **已解决**：D 交付 `stats::calcStudentSubjectRates`、`stats::calcClassSubjectRates`（提交 `1d4e77e D-M3修改版`）后，C 已删除桥接的三个函数，改为直接调用，输出数值与桥接版一致。
2. ~~8.6「个人与所属班级同场对比」~~ **已接入**：用 D 的双组 `chart::exportRadarHtml` 重载，新增 `exportCompareRadar`，用例 C-113 通过。
3. `tests/d-m2.cpp`（2 项）与 `tests/d-m3.cpp`（9 项）期望过期，仍需 D 更新（用 D 现在的源文件跑仍失败）。
4. 浏览器截图（趋势图、个人/雷达对比图各 1~2 张）与个人视频待补。
5. 全组测试汇总、PDF 报告与最终 M3 tag 由 A 汇总。
