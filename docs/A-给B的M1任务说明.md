# 给 B 的 AI 助手：只完成 M1 交接

使用者是刘宇晨（学号 26123346，B）。项目是 C++17 学生成绩管理系统。本次任务只处理 **M1 设计交付**；请先读取仓库现状，再修改文件。课程 M1 要求场景、数据文件格式、功能模块图和样例数据；本组另外要求公共接口能供 A/C/D 使用。

## 当前事实

- `data/students.txt`、`data/exams.txt`、`data/scores.txt` 和 `tests/invalid/*.txt` 已提交。`tools/check-fixtures.ps1` 已能检查样例。
- B 的接口与格式文档已存在，但 `docs/B-数据格式与校验规范.md` 与较新的 `docs/B-接口交接.md` 在表头、空行计数和报告字段上有冲突。
- B 的 `fileio.h/.cpp` 被上传到了 `.vscode/`。仓库目前没有 `include/fileio.h`、`src/fileio.cpp`。M1 先把公共头文件放到正确目录；实现文件归位可由 B 在后续实现阶段处理。
- A 的 `model.h`、`list.h`、`main.cpp` 已提交。不要重定义 A 的类型，也不要修改 A/C/D 的文件。

## 本次允许修改

- `include/fileio.h`（由 B 从自己上传的版本核对后建立）
- `docs/B-接口交接.md`
- `docs/B-数据格式与校验规范.md`
- `docs/B-样例与验收.md`、`docs/B-编译运行说明.md` 中确有过时内容的部分
- `tools/check-fixtures.ps1`，仅当样例脚本确有问题时

不要把 `.vscode/fileio.cpp` 当作 M1 必交实现来扩写；不要修改 `src/main.cpp`、`include/list.h` 或其他成员文件。发现跨模块冲突时，列出需组长确认的差异。

## 要完成的 M1 内容

1. **确定三文件契约。** 在 B 的文档中统一九科顺序、精确表头、字段数、分隔符、`-` 的含义、零分、考试不考科目、重复键、无效引用、非法分数、加载顺序和保存设计。统一“第一非空行是表头、空白行不计数、`LoadReport` 只有四个计数字段”的当前接口约定；若 B 认为应改动，先写成待全组评审项，不要让两份文档继续互相矛盾。
2. **交付公共头文件。** 在 `include/fileio.h` 中只声明以下类型和函数，签名须与 A 的调用及 `AI开发说明-学生成绩管理系统.md` 第 3.3 节一致：

   ```cpp
   #pragma once
   #include <string>
   #include "list.h"

   struct LoadReport {
       int examCount = 0;
       int studentCount = 0;
       int scoreCount = 0;
       int skippedCount = 0;
   };

   namespace fileio {
   Result loadExams(const std::string& path, ExamList& exams, LoadReport& report);
   Result loadStudents(const std::string& path, StudentList& students, LoadReport& report);
   Result loadScores(const std::string& path, const ExamList& exams,
                     StudentList& students, LoadReport& report);
   Result loadAll(const std::string& dataDir, ExamList& exams,
                  StudentList& students, LoadReport& report);
   Result saveAll(const std::string& dataDir, const ExamList& exams,
                  const StudentList& students);
   }
   ```

3. **复核样例证据。** 正常样例应为考试 3、学生 6、成绩 13、跳过 0；异常组跳过 28 条。“58 条”是正常与异常两组合计的记录判定数，不是异常记录数。把检查命令和实际结果写入 B 的 M1 验收文档；不要把脚本检查写成 C++ 加载测试。
4. **交接给 A。** 列出头文件路径、函数签名、数据规则、仍待全组决定的问题。确认 M1 文档已经对应仓库中的真实文件，不宣称完整程序已编译。

## 自查与提交

- 检查 `include/fileio.h` 能单独被 C++17 源文件包含，且不重复定义 `Result`、链表或九科常量。
- 运行 `powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\check-fixtures.ps1`，记录真实结果。
- 展示本次修改文件、关键差异、验证结果和仍需组长确认的问题。由刘宇晨本人检查后，用自己的 Git 账号提交，提交说明写明具体改动。
- M1 不要求在此任务中实现文件读写、完成全项目链接或创建 `M1` tag；tag 由组长在全组评审后统一处理。
