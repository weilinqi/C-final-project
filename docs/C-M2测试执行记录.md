# C 模块 M2 测试交付与执行记录

使用者：张梓玥（角色 C，学号 26123341）
对应任务：`docs/A-给C的M2任务说明(2).md` 第 6 节“必须补交的测试和文档”
记录时间：2026-12-27

---

## 1. 本次交付的文件

| 文件 | 作用 |
|---|---|
| `tests/c-fixture.h` | 测试公共夹具：真实链表数据构造（E01/E02/E03、六名学生、十三条记录）、输出捕获、`orderOf` 顺序快照 |
| `tests/c-m2.cpp` | 业务函数测试：学生 / 考试 / 新增成绩 / 修改成绩 / 删除成绩 / 查询 / 排序 / 排名 / 小数同分 / 空链单结点 |
| `tests/c-menu.cpp` | 菜单测试：脚本化输入驱动真实 `ui_menu.cpp` + `ui_input.cpp`，覆盖 8 类菜单场景 |
| `tests/c-integration.cpp` | 集成测试：专用数据加载 → 修改 → 主动保存 → 重启重读 → 数据与总分一致 |
| `tests/c-data/exams.txt`<br>`tests/c-data/students.txt`<br>`tests/c-data/scores.txt` | **专用测试数据**：含 `E04`（完全无成绩记录）与 `E05`（只有全缺考记录）两场考试 |
| `tools/test-c-m2.ps1` | Windows 一键入口：依次编译并运行上面三个测试，任一失败即 `throw` |

放到仓库的位置：`tests/`、`tools/` 各自根目录，与 `tests/a-m2.cpp`、`tools/test-d-m2.ps1` 平级。

代码风格：四个测试文件统一 **Allman 花括号**（`{` 独占一行并与语句起始列对齐）+ **4 空格缩进**、无制表符、无行尾空白、单行 `if`/`for` 体一律展开成带花括号的多行块；测试文件里不再有行内块级花括号（只保留 `= {0.0}` 这类数组初始化）。`tests/.clang-format` 固化了这套风格，CLion 的 Reformat Code 会按它排版，且只作用于 `tests/`。

`src/service_query.cpp`（915 行）与 `src/ui_menu.cpp`（799 行）也已按同一套风格统一：`{` 独占一行、4 空格缩进、裸 `if/else/for/while` 体一律补上花括号、`case`/`default` 标签外移一级。改写后做过等价性核对：**去掉注释、空白与花括号后的代码记号流与原文件逐字节一致**（`service_query.cpp` 13439 字符、`ui_menu.cpp` 12015 字符），注释条数也一致（66 / 30 条），即除缩进与新增成对花括号外没有任何语义改动；完整编译通过，`a-m2`(85) 与 C 的三个测试(487) 全绿。

---

## 2. 运行方式

### Windows（与 A、D 的脚本一致）

```powershell
powershell -ExecutionPolicy Bypass -File tools\test-c-m2.ps1
```

### macOS（本机实际执行方式）

```bash
# 1. 业务函数测试
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -Iinclude -Itests \
    src/list.cpp src/service_query.cpp tests/c-m2.cpp -o build/c-m2-tests
build/c-m2-tests

# 2. 菜单测试
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -Iinclude -Itests \
    src/list.cpp src/service_query.cpp src/service_stat.cpp src/ui_input.cpp src/ui_menu.cpp \
    tests/c-menu.cpp -o build/c-menu-tests
build/c-menu-tests

# 3. 集成测试（每次运行前必须重新复制专用数据，因为它会改动并保存数据）
rm -rf build/c-integration-data && cp -R tests/c-data build/c-integration-data
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -Iinclude -Itests \
    src/list.cpp src/service_query.cpp src/fileio.cpp tests/c-integration.cpp \
    -o build/c-integration-tests
build/c-integration-tests build/c-integration-data

# 4. 完整 M2 编译（七个正式源文件）
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
    src/list.cpp src/fileio.cpp src/service_query.cpp src/service_stat.cpp \
    src/ui_input.cpp src/ui_menu.cpp src/main.cpp -o score.exe
```

---

## 3. 实际执行结果（2026-12-27，本机 macOS）

编译器：`Apple clang version 21.0.0 (clang-2100.3.34.2)`，目标 `arm64-apple-darwin25.6.0`。

| 命令 | 实际输出 | 结论 |
|---|---|---|
| `build/c-m2-tests` | `C M2 checks 318, failures 0` | 通过 |
| `build/c-menu-tests` | `C 菜单 checks 109, failures 0` | 通过 |
| `build/c-integration-tests build/c-integration-data` | `C 集成 checks 60, failures 0` | 通过 |
| 七个正式源文件完整编译 | 编译成功，仅 1 个警告 | 通过 |

合计 **487 项断言全部通过，0 失败**。

完整编译的唯一警告：

```
src/ui_menu.cpp:216:28: warning: unused parameter 'exams' [-Wunused-parameter]
  216 | void menuStudent(ExamList& exams, StudentList& students)
```

`menuStudent` 当前用不到 `exams` 参数，属无害警告；如需清零，由 C 在 `menuStudent` 开头加 `(void)exams;`（一处改动，需回归 `c-menu` 测试）。

已确认修复到位的历史阻塞项（本次编译验证）：`service_query.cpp` 不再包含 `bits/stdc++.h`；`ui_menu.cpp` 的 `menuExam` 重定义已消除；`queryByExam` 不再重复打印同一学生、考试不存在时只提示一次（`tests/c-m2.cpp` 中有对应断言）。

---

## 4. 覆盖对照（A 的 M2 第六节表格）

### 4.1 `tests/c-m2.cpp`（318 项）

> 「断言数」是该测试函数内的断言条数；同一函数只归一行，行数可直接相加得 318。

| A 的类别 | 测试函数 | 断言数 | 覆盖要点 |
|---|---|---|---|
| 学生 | `verifyStudentMaintenance` | 41 | 正常增删改、重复学号、1 位与 20 位边界、前导零保留、空/含字母/含空格学号、空文本、竖线分隔符、控制字符、首尾空格、修改不存在、非法修改不改原值、删除带成绩学生（成绩子链释放、他人成绩不受影响）、删除后再查询 |
| 考试 | `verifyExamMaintenance` | 58 | 正常维护、重复编号、`01`/`e_1`/20 位编号、非法编号、闰年 `2024-02-29`/`2000-02-29`、`2025-02-29`/`1900-02-29`、`04-31`/`07-31`、格式错误、空名称、名称含竖线分隔符、零满分、九科全不考、满分 1000 / 1000.01 / 三位小数 / 负数、不考科目满分非 0、删除不存在、删除有成绩（含仅全缺考记录 E05）被拒、**无成绩考试 E04 可删除**、修改不存在、非法修改保持原值、有成绩时允许改名/日期/增加满分、拒绝缩小满分、拒绝改计入状态、无成绩考试可自由改配置 |
| 新增成绩 | `verifyAddScore` | 37 | 正常九科、重复 `DupId`、两位小数、有效零分、满分、缺科（总分不含缺考科目）、缺考槽位占位分数被忽略并归零、全缺考记录与“无记录”区分、学生/考试不存在、不考科目有分、NaN、Inf、超满分、负分、三位小数、非法参数不产生记录 |
| 修改成绩 | `verifyUpdateScore` | 46 | 有分改缺考、缺考恢复、有效零分、整数/小数/满分、`hasScore=false` 忽略传入分数、无记录 `NotFound`、学生/考试不存在、不考科目、科目下标 -1 与 9、超满分、三位小数、负分、NaN、**8 个失败分支逐字段快照对比证明未修改**、缺科记录改单科、全缺考记录恢复并再改回 |
| 删除成绩 | `verifyDeleteScore` | 9 | 正常删除、重复删除、学生/考试不存在、删除后可重新录入同场 |
| 查询 | `verifyQueries` | 35 | 四类查询、按学号展示全部考试与各场总分、查不到、无成绩学生提示、姓名模糊、多个同名、无匹配、按班级、按考试**只显示该场**且每人只出现一次、缺科合计标注、不考标注、考试不存在只提示一次、考试存在但无人有记录 |
| 排序排名 | `verifySorting` + `verifyRanking` + `verifyDecimalTie` | 77 | 四种字段双向、无记录排最后、同值稳定、不考科目与越界科目、不存在考试、排序后新增/删除头尾/清空；总排名只纳入完整成绩者、完整零分参与、同分并列跳号 1,2,2,4、单科排名、不考科目提示、越界提示、空链、考试存在但无人有记录、排名不改变链表顺序；小数同分三人并列后跳第 4 名（总分与单科各一次） |
| 空链/单结点 | `verifyEmptyAndSingle` | 15 | 空链四种排序 + 两种排名、单结点四种排序与排名、无常出现的“不参与”段 |

### 4.2 `tests/c-menu.cpp`（109 项）

> 同一个测试函数会覆盖多行场景（例如 `verifyIllegalInputAndEnding` 同时覆盖「非法输入」和「输入中途结束」），因此**行数不可相加**；函数级计数为：`verifyMenuReachability` 11、`verifyStudentMenu` 9、`verifyScoreMenuAdd` 13、`verifyScoreMenuUpdate` 14、`verifyQueryMenu` 9、`verifySortAndRankMenu` 27、`verifyIllegalInputAndEnding` 12、`verifyContinuousOperation` 14 = 109。

| A 的类别 | 测试函数 | 断言数 | 覆盖要点 |
|---|---|---|---|
| 选项可达 / 返回上级 | `verifyMenuReachability` | 11 | 主菜单 1~8 全部可达（含 8 的 M3 提示）、每个子菜单 0 返回上级并重新显示主菜单、空操作不改变数据 |
| 非法输入 | `verifyStudentMenu`、`verifyIllegalInputAndEnding` | 21 | 学号格式非法循环重问、主菜单非整数/超范围/负数三次拦截、`readScore` 超满分重问 |
| 小数 / 缺考 | `verifyScoreMenuAdd`、`verifyScoreMenuUpdate` | 27 | 一位小数录入 90.5、`-` 改为缺考后再恢复为 85.5、`hasScore` 标记与总分逐步核对（526.5 → 436.5 → 522） |
| 不考科目 | 同上 | 同上 | `E02` 的物理/化学不被询问、`countOf` 断言提示行不出现；修改成绩选到不考科目只提示不改数据；排序选到不考科目有提示 |
| 连续操作 | `verifyContinuousOperation` | 14 | 同一会话：新增学生 → 新增九科成绩 → 按学号查询 → 按总分排序 → 总分排名 → 总分统计 → 退出，数据与输出逐项核对 |
| 输入中途结束 | `verifyIllegalInputAndEnding` | 12 | 空脚本立即 `InputEnded`；学生录入到学号就结束不留半条学生；成绩录到第一科就结束不留半条成绩 |
| 统计结果显示 | `verifySortAndRankMenu` | 27 | 总分统计（有效人数 4、平均 712、最高 1050、最低 0、及格率 75%、五档 1,0,0,2,1）、单科统计（含最高/最低/满分）、考试不存在提示、排名并列与跳号 |

### 4.3 `tests/c-integration.cpp`（60 项）

| A 的类别 | 覆盖要点 |
|---|---|
| 集成 | 从 `tests/c-data` 加载（4 场考试 / 4 名学生 / 6 条成绩 / 跳过 0 条）→ 无成绩考试 `E04` 可改可删、`E05` 与 `E01/E02` 被拒删 → 新增学生、新增成绩、修改成绩、全缺考恢复单科 → 排序与排名 → `fileio::saveAll` 主动保存 → 重新 `loadAll`（3 场 / 5 人 / 7 条 / 跳过 0 条）→ 逐条核对总分、缺考与不考标记、新增学生信息 → 遍历内存自查“每条记录总分 == 计入且有成绩科目之和” → 验证重启后查询、按已删除的 `E04` 查询、新增考试仍可用 |

`tests/c-integration.cpp` 的 `main` 就是单函数，60 项断言集中在这里。

---

## 5. 旧预期修订（A 第六节点名要求）

| 旧文档写法 | 现状（B 的规则 + 本次测试断言） |
|---|---|
| “学号 `123` 非法” | **非法只在长度或字符集不满足时**：学号为 1~20 位纯数字，`123`、`7`、`00000007` 都合法，前导零原样保留。测试：`学生：1 位学号合法`、`学生：前导零学号合法`、`学生：前导零学号原样保留` |
| “`01` 考试编号非法” | 考试编号为 1~20 位字母、数字、下划线，`01`、`e_1`、20 位数字都合法。测试：`考试：旧预期纠正，01 编号合法`、`考试：小写字母与下划线编号合法` |
| “用 E03 测无成绩考试” | **不可行**：现有 `data/scores.txt` 中 E03 有 3 条成绩记录。改用**专用数据** `tests/c-data` 的 `E04`（完全无成绩）与 `E05`（只有全缺考记录） |

`docs/C-testcases.md` 中 C-30、C-32 两条旧用例的预期已在 `docs/C-testcases.md` M2 修订版中改掉（C-30 学号 1~20 位纯数字、C-32 考试编号含纯数字），E03 相关的无成绩考试用例也已改用 `tests/c-data` 的 E04/E05。

---

## 6. 专用测试数据 `tests/c-data` 说明

为什么另建：`data/` 里 E01 有 6 条、E02 有 4 条、E03 有 3 条成绩记录，**没有任何一场“无成绩考试”**，而 A 的 C5 规则要求“无成绩时允许修改合法配置”“任何学生已有成绩记录时拒绝删除（含全缺考记录）”，必须两种考试都在。

| 文件 | 内容 | 用途 |
|---|---|---|
| `exams.txt` | `E01` 期中考试（全计入，语数英 150）、`E02` 期末考试（物理化学 `-`）、**`E04` 无成绩考试**（物理化学 `-`）、**`E05` 全缺考考试**（九科 100） | E04 可删可改；E05 只被全缺考记录引用，也必须拒删 |
| `students.txt` | 20230101 张三 / 20230102 李四 / 20230103 王五 / 00000006 林八（前导零） | 覆盖普通、缺科、前导零学号 |
| `scores.txt` | 6 条：E01 四人（899 / 750.75 两位小数 / 缺数学 670 / 完整零分 0）+ E02 一人（752，物理化学不考）+ **E05 一条全缺考（20230102）** | 覆盖小数、缺科、完整零分、不考、全缺考五种形态 |

`E04` 是唯一一场**没有任何成绩记录**的考试，`E05` 是唯一一场**只有全缺考记录**的考试，这是本次两份测试数据存在的新增理由。

专用数据只被 `tests/c-integration.cpp` 使用；`tests/c-m2.cpp` 与 `tests/c-menu.cpp` 直接在内存里构造同样的链表夹具（`tests/c-fixture.h`），不读写任何文件，改坏 `data/` 也不会影响它们。

---

## 7. 关键手算对照（便于人工复核）

| 场景 | 手算 | 断言标签 |
|---|---|---|
| 20230101 E01 总分 | 118+132+126+82+88+90+85+87+91 = **899** | `新增成绩：总分 899` |
| 20230102 E03 总分 | 80.5+90+85.25+70+80+90+80+85+90 = **750.75** | `新增成绩：小数总分 750.75` |
| 20230104 E01（数学缺考） | 100+110+70+80+60+75+85+90 = **670** | `新增成绩：缺科总分 670` |
| E01 总排名 | 1050 / 899 / 899 / 0 → 第 1、2、2（并列）、**4** | `排名：同分并列后跳号，不出现第 3 名` |
| E01 数学单科排名 | 150 / 132 / 132 / 0 → 1、2、2、**4**；数学缺考不进榜 | `排名：单科完整零分参与并跳号` |
| E02 总排名 | 850 / 752 / 510（20230104 英语缺考不参与） | `排名：E02 第 3 名 510` |
| 排序 E01 降序（学号升序起点） | 1050→1050(03)、899(06→01 稳定)、670(04)、0(02→05 稳定) | `排序：E01 总分降序结果正确（1050/899/899/670/0/0）` |
| 小数三人同分 | 750.75 ×3 + 540 → 第 1、1（并列）、1（并列）、**4** | `小数同分：三人并列后跳号到第 4` |
| 菜单统计 E01 | 有效 4 人、平均 712、最高 1050、最低 0、及格率 75%、五档 1,0,0,2,1 | `统计菜单：E01 平均分 712` |
| 菜单统计 E02 语文 | 有效 4 人、平均 115.25、最高 150、最低 90、满分 150 | `统计菜单：E02 语文单科指标（含最高最低）` |
| 集成 E01 修改后 | 20230101 语文 118→100，899→**881** | `集成：20230101 修改后总分 881` |

---

## 8. 仍需完成

1. ~~修订 `docs/C-testcases.md`~~ **已完成**：C-01 ~ C-102 全部补齐「实际结果 + 判定 + 断言标签」，两条旧预期改掉，E03 的无成绩考试用例改为专用数据 E04/E05。
2. ~~更新 `docs/C-菜单及函数清单、正误输入提示.md`~~ **已完成**：输入格式表按 B 的规则（学号 1~20 位纯数字、考试编号 1~20 位字母数字下划线）、补 M2 新增六个函数签名、提示文案改为代码真实字符串、标注 M2/M3 状态、修正 `handleMenuChoice` 返回值描述。
3. ~~写 C 的开发记录~~ **已完成**：`docs/C-M2开发记录.md`（编译错误 6 条 + 逻辑修复 21 条 + 回归结果）。
4. `ui_menu.cpp:216` 的 `unused parameter 'exams'` 警告清理（可选，需回归 `c-menu`）。
5. M3 待 D 交付 `calcStudentSubjectRates`、`calcClassSubjectRates` 与双组雷达图重载后，再补菜单 8 的「分析与图表」和对应测试。
6. 向 A 提交：修改文件清单、测试源码与命令、实际结果（本文件）、本人 commit hash。

---

## 9. 本轮新增的两处断言（318 / 109 的来源）

| 新增断言 | 位置 | 目的 |
|---|---|---|
| `排名：考试存在但无人有记录时总分排名提示暂无有效成绩`<br>`排名：无人有记录时所有学生都列为不参与`<br>`排名：考试存在但无人有记录时单科排名提示暂无有效成绩` | `tests/c-m2.cpp:verifyRanking`（28 → 31） | 让 `docs/C-testcases.md` 的 C-24 用「无人有成绩的考试」而不是已含成绩的 E03 来验证 |
| `学生菜单：修改不存在与删除不存在各提示一次未找到` | `tests/c-menu.cpp:verifyStudentMenu`（8 → 9） | 让 C-05「删除不存在的学生」在菜单层也有断言 |
