# C 模块 M2 开发记录（张梓玥 · 学号 26123341）

> 记录范围：M2 阶段的**真实编译错误、原因、修复方式与回归结果**，以及按组长 A 的《给 C 的 AI 工具的 M2 修复与补齐任务说明》完成的逻辑修复与测试交付。
> 记录时间：2026-12-27
> 编译环境：`Apple clang version 21.0.0 (clang-2100.3.34.2)`，`arm64-apple-darwin25.6.0`（Windows 上为 MinGW GCC，命令一致）

---

## 1. 本轮交付概览

| 类别 | 内容 |
|---|---|
| 修改的源文件 | `src/service_query.cpp`、`src/ui_menu.cpp`（会话期间修正默认参数、头文件、重复定义与逻辑错误） |
| 新增测试 | `tests/c-fixture.h`、`tests/c-m2.cpp`、`tests/c-menu.cpp`、`tests/c-integration.cpp`、`tests/c-data/{exams,students,scores}.txt`、`tools/test-c-m2.ps1` |
| 更新文档 | `docs/C-testcases.md`（C-01~C-102 含实际结果）、`docs/C-菜单及函数清单、正误输入提示.md`（格式规则与函数清单修订）、`docs/C-M2测试执行记录.md`（本轮新增） |
| 回归结果 | `c-m2` 318 项、`c-menu` 109 项、`c-integration` 60 项，**合计 487 项断言全部通过，0 失败**；七个正式源文件完整编译通过 |
| 遗留 | 1 个无害警告（`ui_menu.cpp:216 unused parameter 'exams'`）；菜单 8 待 D 的 M3 接口 |

---

## 2. 真实编译错误：现象、原因与修复

### 2.1 `bits/stdc++.h` 找不到（macOS 直接编不过）

```text
src/service_query.cpp:2:10: fatal error: 'bits/stdc++.h' file not found
    2 | #include <bits/stdc++.h>
      |          ^~~~~~~~~~~~~~~~~
```

- **现象**：Windows 的 MinGW GCC 能编过，macOS 的 clang 直接失败；A 的 AI 开发说明也禁止依赖 GCC 扩展头。
- **原因**：沿用了竞赛习惯写的 `bits/stdc++.h`，它不是标准头文件。
- **修复**：改成实际用到的标准头 `#include <cmath> <iomanip> <iostream> <string>`（`service_query.cpp` 与 `ui_menu.cpp` 两个文件都改）。
- **回归**：clang 与 GCC 都能编译；`g++ -std=c++17 -Wall -Wextra -Wpedantic` 无警告无错误。
- 备注：仓库里另有一个 `include/bits/stdc++.h` 的 MSVC 兼容垫片（不是 C 的文件，属 A 侧改动），C 的源码不再使用它。

### 2.2 `updateScore` 重复指定默认参数

```text
src/service_query.cpp:462:43: error: redefinition of default argument
  462 |                    bool hasScore=true)
      |                                           ^
```

- **原因**：头文件声明已写 `bool hasScore = true`，`.cpp` 的定义又写了一遍默认值。C++ 规定默认实参只能在一处给出。
- **修复**：默认值只保留在 `include/service_query.h` 的声明里，定义写 `bool hasScore`。
- **回归**：编译通过；菜单按 7 参数调用（`readScore` 的 `bool` 直接作为 `hasScore` 传入）正常。

### 2.3 `menuExam` 重定义

```text
src/ui_menu.cpp:539:6: error: redefinition of 'menuExam'
  539 | void menuExam(ExamList& exams, StudentList& students) {
      |      ^~~~~~~~~
src/ui_menu.cpp:451:6: note: previous definition is here
```

- **原因**：补齐考试子菜单时把同一个函数粘了两遍（451 行与 539 行两份实现），两份内容还不完全一致。
- **修复**：删掉后一份，保留带 `pauseScreen()`、错误提示更完整的一份。
- **回归**：编译通过；`c-menu` 测试对考试菜单的删除/修改路径有断言（`考试：…拒绝删除…`（业务层）、菜单层 `❌ 该考试已有成绩记录，无法删除` 等分支由 `tests/c-menu.cpp` 与集成测试覆盖）。

### 2.4 多余右花括号导致命名空间提前闭合（A 在检查报告里点名）

- **现象**：约 343 行处多了一个 `}`，后续函数被编译器当成「全局作用域里再定义」，报出一串 `expected unqualified-id` / 未声明标识符。
- **原因**：改写子菜单时留下的编辑残留。
- **修复**：按函数逐个核对括号层级，删除多余 `}`，确认 `namespace { ... }` 与 `namespace ui { ... }` 各自完整闭合。
- **回归**：编译通过；`ui::showMainMenu` / `ui::handleMenuChoice` 两个公共符号定义正常，`main.cpp` 链接通过。

### 2.5 `menuScore` 里 `case2:` 不是 case 分支

- **现象**：选项 2 点进去直接落到 `default` 什么都不做。
- **原因**：漏了空格，`case2:` 被当成普通标号语句，`case 2:` 分支其实不存在。
- **修复**：改为 `case 2:`。
- **回归**：`c-menu` 测试的「改缺考 / 恢复 / 不考科目提示 / 无记录提示」四个会话都走的 `case 2`，全部通过（`成绩菜单：改缺考后总分 436.5`、`成绩菜单：选到不考科目有明确提示` 等）。

### 2.6 未使用参数警告（未清除，已记录）

```text
src/ui_menu.cpp:216:28: warning: unused parameter 'exams' [-Wunused-parameter]
  216 | void menuStudent(ExamList& exams, StudentList& students)
```

- **原因**：`menuStudent` 只操作学生，当前用不到 `exams`。
- **处理**：**保留未改**（加 `(void)exams;` 需要一次回归）。已列入 M3 待办，不影响功能。

---

## 3. 逻辑错误与修复（对应 A 任务说明第 3、4、5 节）

| 编号 | 问题 | 原实现 | 修复后 | 回归证据（断言标签） |
|---|---|---|---|---|
| C1-a | 菜单新增成绩时跳过计入科目 | `menuScore` 的循环条件写成 `if (included[i]) continue;`，导致计入科目不读、不考科目反而去读 | `if (!included[i]) continue;`——不考科目直接跳过，`hasScore[i]` 保持 `false` | `成绩菜单：不考科目物理不被询问`、`成绩菜单：计入科目政治被询问一次` |
| C1-b | `addScore` 的条件优先级错乱 | `if (hasScore[i] && scores[i] < 0.0 \|\| scores[i] > fullScore[i])`——`\|\|` 会把「本来缺考」的槽位也判成越界 | 改为按分支判断：缺考先 `continue`，有成绩才查 `included`、有限性、范围、两位小数 | `新增成绩：缺科返回 Ok`、`新增成绩：不考科目有分返回 Invalid`、`新增成绩：NaN 返回 Invalid` |
| C1-c | 缺考槽位的占位分数被写进数据 | 缺考分支只是跳过，靠调用方传 0 | 统一用 `clean[]`/`flags[]` 重新组装，缺考槽位强制 `0` 与 `false` | `新增成绩：缺考槽位统一归零并标记 false` |
| C1-d | 总分没按「计入且有成绩」标准计算 | 早期按全部有效科目累加 | 只累加 `hasScore[i]` 且科目在 `included` 内的分数 | `新增成绩：缺科总分 670（不含缺考科目）`、`新增成绩：总分 899` |
| C2-a | `updateScore` 两位小数检查方向写反 | `if (fabs(score*100 - round(score*100)) == 0) return Invalid;`——恰好两位小数反而被判非法 | `if (fabs(score*100.0 - std::round(score*100.0)) > 1e-6) return Invalid;`，与 B 的保存契约同容差 | `修改成绩：小数总分 881.25`、`修改成绩：三位小数返回 Invalid` |
| C2-b | 该场成绩不存在时返回了 `DupId` | 复用重复学号分支的错误码 | 返回 `NotFound` | `修改成绩：无成绩记录返回 NotFound` |
| C2-c | 科目越界/不考科目直接访问数组 | 先取 `exam->included[subject]` 再判下标 | 先把下标范围与 `included` 一起判，越界即 `Invalid` | `修改成绩：科目下标 -1 返回 Invalid`、`修改成绩：科目下标 9 返回 Invalid` |
| C2-d | 失败时可能已改一半 | 边校验边写字段 | 全部校验通过后再写 `score/hasScore`，最后统一 `computeTotal` 重算总分 | `修改成绩：所有失败分支均未修改原记录`（逐字段快照对比） |
| C3-a | 业务函数不校验学号/文本 | 只判姓名班级非空，直接调用 `addStudent` 能造出非法数据 | 加 `isValidStudentId`（1~20 位纯数字）、`isValidText`（非空、无 `\|`、无控制字符、无首尾空白），业务层与菜单层双重校验 | `学生：空学号返回 Invalid`、`学生：姓名含控制字符返回 Invalid`、`学生：姓名首空格返回 Invalid` |
| C3-b | 链表操作返回值未检查 | 忽略 `remove()` 的 `bool` | 按返回值返回 `Ok/NotFound`、`Ok/DupId` | `学生：重复删除返回 NotFound`、`学生：重复学号返回 DupId` |
| C4-a | `queryByExam` 双重循环重复打印 | 外层遍历学生、内层再遍历该生成绩并重复打印，同一学生被打印 2~3 次 | 每名学生只做一次 `student->scores.find(examId)`，命中就打印这一场 | `查询：按考试每个有记录的学生只出现一次`、`查询：按考试不重复打印同一学生` |
| C4-b | 考试不存在时缺 `return`，出现两次「未找到」并可能空指针 | `if (exam == nullptr) { cout...; }` 之后继续往下跑 | 立即 `std::cout << "未找到考试 " << examId; return Result::NotFound;` | `查询：考试不存在只提示一次`、`查询：考试不存在提示` |
| C4-c | 按考试查询显示了其他考试 | 命中后调用「打印该生全部考试」的函数 | 新增内部函数 `printStudentExam`，只打印指定那场，并标注 `不考`、缺考与「缺科，为已录入科目合计」 | `查询：按考试不显示其他考试`、`查询：按考试标注不考科目`、`查询：按考试标注缺科总分为合计` |
| C5-a | `addExam` 满分校验过松 | 只查 `≥0` | 至少一科计入；计入满分 `(0,1000]` 且最多两位小数；不考科目满分必须为 0 | `考试：计入科目零满分非法`、`考试：九科全不考非法`、`考试：计入满分 1000.01 非法`、`考试：不考科目满分非 0 非法` |
| C5-b | 日期只查格式不查真实性 | 只判长度与分隔符 | 校验月份 1~12、大小月天数、闰年规则（含整百年） | `考试：闰年 2024-02-29 合法`、`考试：非闰年 2025-02-29 非法`、`考试：1900-02-29 非法`、`考试：4 月 31 日非法` |
| C5-c | 删除考试不判是否被成绩引用 | 直接 `exams.remove(id)` | 新增内部函数 `hasScoreOfExam`，任何学生有该场记录（**含全缺考**）即返回 `Invalid` 拒绝删除 | `考试：已有成绩的 E01 拒绝删除`、`考试：仅有全缺考记录的 E05 也拒绝删除`、`集成：E05 只有全缺考记录，拒绝删除` |
| C5-d | 修改考试可能破坏已有成绩 | 允许任意改满分与计入状态 | 有成绩时允许改名/日期/增加满分，拒绝缩小满分或改计入状态；全部校验通过后一次写入 | `考试：已有成绩时缩小满分返回 Invalid`、`考试：已有成绩时改变计入状态返回 Invalid`、`考试：拒绝缩小满分后满分不变` |
| C6-a | 排序没区分有无有效值 | 直接比较分数，缺考被当 0 参与排序 | 无记录/缺考者排最后并保持原相对顺序；同值用 `scoreEquals`（两位小数容差）判等返回 `false`，保持稳定 | `排序：无 E03 记录者排最后并保持原序`、`排序：单科降序结果正确（150/132/132/0，缺考排最后）` |
| C6-b | 排序自己动指针 | 早期手写链表重排 | 统一调用 A 的 `StudentList::sort` 比较器，不碰指针 | `排序：E01 总分降序结果正确（1050/899/899/670/0/0）` |
| C6-c | 排名把不完整成绩也算进去 | 所有有记录者都参与 | 总排名只纳入「该场全部计入科目都有有效成绩者」（完整零分可参加）；单科排名只纳入该科有有效成绩者 | `排名：完整零分参与并跳号到第 4 名`、`排名：E02 英语缺考者不参与总排名` |
| C6-d | 排名可能改动链表顺序 | 直接对链表排序 | 改用 `new const StudentNode*[n>0?n:1]` 临时指针数组 + 手写插入排序 + `delete[]`，链表原序不动 | `排名：总分排名不改变链表顺序`、`排名菜单：排名不改变链表顺序` |
| C6-e | 并列名次没跳号 | 固定 `i+1` | `tie = i>0 && scoreEquals(cur, prev)`；`if (i>0 && !tie) rank = i+1;` → 1,2,2,4 | `排名：同分并列后跳号，不出现第 3 名`、`小数同分：三人并列后跳号到第 4` |
| C6-f | 单科排名不判非法科目 | 直接下标访问 | 越界输出 `输入无效`，不考科目输出 `该场考试不考 <科目>`，考试不存在输出 `未找到考试 <id>` | `排名：越界科目提示输入无效`、`排名：不考科目有明确提示` |
| 5-x | 统计菜单未接入 D 的 M2 新字段 | 只显示有效人数、平均、得分率、及格率 | 接入 `SubjectRate::maxScore/minScore/fullScore`，输出最高/最低/满分；总分统计输出五档分布；`validCount=0` 与考试不存在各有准确提示 | `统计菜单：E02 语文单科指标（含最高最低）`、`统计菜单：E01 总分五档分布 1,0,0,2,1`、`统计菜单：E02 物理不考，有效人数 0` |

---

## 4. 回归结果（本轮真实执行）

### 4.1 完整 M2 编译（七个正式源文件）

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
    src/list.cpp src/fileio.cpp src/service_query.cpp src/service_stat.cpp \
    src/ui_input.cpp src/ui_menu.cpp src/main.cpp -o score.exe
```

结果：编译成功，仅 1 个警告（`src/ui_menu.cpp:216: unused parameter 'exams'`）。

### 4.2 三个可重复 C++ 测试

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -Iinclude -Itests src/list.cpp src/service_query.cpp tests/c-m2.cpp -o build/c-m2-tests
build/c-m2-tests                                  # C M2 checks 318, failures 0

g++ -std=c++17 -Wall -Wextra -Wpedantic -g -Iinclude -Itests \
    src/list.cpp src/service_query.cpp src/service_stat.cpp src/ui_input.cpp src/ui_menu.cpp tests/c-menu.cpp -o build/c-menu-tests
build/c-menu-tests                                # C 菜单 checks 109, failures 0

build/c-integration-tests build/c-integration-data # C 集成 checks 60, failures 0
```

- 合计 **487 项断言，0 失败**。
- 每个测试都可重复执行；`c-integration-tests` 每次运行前重新复制 `tests/c-data`。
- 断言标签与被覆盖的 A 任务说明类别对应关系见 `docs/C-M2测试执行记录.md` 第 4 节。

### 4.3 真实可执行文件的手工菜单回归

用专用数据 `tests/c-data` 的副本启动 `score.exe`，输入 `2 → 2 → E04` 删除无成绩考试，再退出保存：

```text
加载完成：考试 4 场，学生 4 人，成绩 6 条，跳过 0 条。
✅ 已删除考试 E04
数据保存成功，目录为 build/menudata。
```

保存后的 `exams.txt` 只剩 `E01`、`E02`、`E05`（`E04` 已删、`E05` 因有全缺考记录仍保留）；总分与缺考标记经重新加载后逐条核对一致。

---

## 5. 遗留与依赖

| 项 | 状态 | 说明 |
|---|---|---|
| `ui_menu.cpp:216` 未使用参数警告 | 待办 | 加 `(void)exams;` 即可，需回归 `c-menu` |
| 菜单 8「分析与图表」 | 依赖 D（M3） | 缺 `stats::calcStudentSubjectRates`、`calcClassSubjectRates` 与双组雷达图重载；当前输出 `分析与图表将在 M3 实现。` |
| `service.h` / `ui.h` 归属口径 | 待 A 确认 | M1 分工计划写 `service.h` 是 A 的汇总头，仓库现状如此；C 未新增或改名任何文件 |
| 本人 commit hash | 待提交后填写 | 本轮修改文件：`src/service_query.cpp`、`src/ui_menu.cpp`、`tests/c-*`、`tests/c-data/*`、`tools/test-c-m2.ps1`、`docs/C-*` |
