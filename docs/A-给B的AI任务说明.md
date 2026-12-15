# 给 B 的 AI 助手：文件模块任务说明

> 使用者：刘宇晨（B，学号 26123346）  
> 项目：学生成绩管理系统（C++17）  
> 当前阶段：M1 接口冻结 / M2 文件模块实现准备

## 0. 给 AI 的第一条身份说明

```text
我是刘宇晨，学号 26123346，角色 B。
我负责文件读写、三份数据格式、字段校验、样例数据和编译运行说明。
我只允许修改 include/fileio.h、src/fileio.cpp、docs/B-接口交接.md、
docs/B-编译运行说明.md、tools/check-fixtures.ps1。
不要修改 include/model.h、include/list.h、src/list.cpp、src/main.cpp、
include/service_query.h、include/service_stat.h、include/chart.h、
include/ui_input.h、include/ui_menu.h 或任何其他人的文件。
```

AI 开始写代码前必须先复述：使用者身份、允许修改的文件、固定接口，以及哪些公共类型不能重新定义。

## 1. 当前仓库事实

已经存在：

```text
include/model.h
include/list.h
src/list.cpp
include/ui_input.h
src/ui_input.cpp
include/service_query.h
include/ui_menu.h
src/main.cpp
data/students.txt
data/exams.txt
data/scores.txt
tests/invalid/*.txt
tools/check-fixtures.ps1
```

截至 2026-12-15，B 的实现已上传到 `.vscode/fileio.h`、`.vscode/fileio.cpp`，但目标位置仍缺：

```text
include/fileio.h
src/fileio.cpp
```

请 B 本人将这两个文件归位并提交到上述目标位置。`src/main.cpp` 已按下面的冻结接口调用文件模块；无需改动 A 的入口来迁就旧接口。

## 2. 唯一允许的 fileio 公共接口

`include/fileio.h` 必须使用以下内容，不得改名、改参数或新增其他公共函数：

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

Result loadExams(const std::string& path,
                 ExamList& exams,
                 LoadReport& report);

Result loadStudents(const std::string& path,
                    StudentList& students,
                    LoadReport& report);

Result loadScores(const std::string& path,
                  const ExamList& exams,
                  StudentList& students,
                  LoadReport& report);

Result loadAll(const std::string& dataDir,
               ExamList& exams,
               StudentList& students,
               LoadReport& report);

Result saveAll(const std::string& dataDir,
               const ExamList& exams,
               const StudentList& students);

} // namespace fileio
```

注意：

- `LoadReport` 只能有这四个计数字段。
- 不要增加 `loaded`、`skipped`、`ignoredBlank`、`errors` 等旧草案字段。
- 不要增加 `std::string& error` 参数。
- `loadScores` 的 `exams` 参数必须是 `const ExamList&`。
- 公共函数只能放在 `namespace fileio` 中。

## 3. 必须使用的现有数据结构和链表方法

不要在 fileio 中重新定义学生、考试、成绩、链表或 `Result`。

现有类型：

```cpp
ScoreNode
ScoreList
StudentNode
StudentList
ExamNode
ExamList
Result
SUBJECT_COUNT
SubjectIndex
```

可用链表方法：

```cpp
bool ScoreList::add(const std::string& examId,
                    const double scores[SUBJECT_COUNT],
                    const bool hasScores[SUBJECT_COUNT],
                    double total);
ScoreNode* ScoreList::find(const std::string& examId) const;
ScoreNode* ScoreList::head() const;
int ScoreList::size() const;
void ScoreList::clear();

bool StudentList::add(const std::string& id,
                      const std::string& name,
                      const std::string& className);
StudentNode* StudentList::find(const std::string& id) const;
StudentNode* StudentList::head() const;
int StudentList::size() const;
void StudentList::clear();

bool ExamList::add(const std::string& id,
                   const std::string& name,
                   const std::string& date,
                   const double fullScores[SUBJECT_COUNT],
                   const bool included[SUBJECT_COUNT]);
ExamNode* ExamList::find(const std::string& id) const;
ExamNode* ExamList::head() const;
int ExamList::size() const;
void ExamList::clear();
```

关键字段：

```cpp
StudentNode::id / name / className / scores / next
ScoreNode::examId / score[9] / hasScore[9] / total / next
ExamNode::id / name / date / fullScore[9] / included[9] / next
```

## 4. 数据文件格式

九科固定顺序：

```text
语文、数学、英语、物理、化学、政治、历史、地理、生物
```

### students.txt

```text
学号|姓名|班级
20230101|张三|计科2301
```

### exams.txt

```text
考试编号|考试名称|日期|九科满分
E01|期中考试|2026-04-20|语文:150;数学:150;英语:150;物理:100;化学:100;政治:100;历史:100;地理:100;生物:100
E02|期末考试|2026-06-25|语文:150;数学:150;英语:150;物理:-;化学:-;政治:100;历史:100;地理:100;生物:100
```

- `-` 表示该场考试不考该科。
- `included[i] = true` 时 `fullScore[i] > 0`。
- `included[i] = false` 时 `fullScore[i] = 0`。

### scores.txt

```text
学号|考试编号|语文|数学|英语|物理|化学|政治|历史|地理|生物
20230101|E01|118|132|126|82|88|90|85|87|91
20230105|E01|-|-|-|-|-|-|-|-|-
```

- 考试计入科目：数字是有效成绩，`-` 是缺考。
- 考试不计入科目：只能写 `-`。
- `0` 是有效成绩，`hasScore[i] = true`。
- `-` 是缺考，`hasScore[i] = false`，分数置 0。
- `ScoreNode.total` 只累加 `included[i] && hasScore[i]` 的科目。

## 5. 加载行为要求

### 通用

- UTF-8，允许开头 BOM，兼容 LF/CRLF。
- 使用 `std::ifstream`、`std::getline`、`std::ofstream`。
- 禁止 `vector`、`list`、`map`、`set`、`std::sort` 等 STL 容器/算法。
- 字段切分使用固定大小原生数组，建议实现：

```cpp
int splitTo(const std::string& line,
            char delimiter,
            std::string out[],
            int maxOut);
```

- `splitTo`、数字解析、日期校验等辅助函数必须放在 `src/fileio.cpp` 的匿名命名空间。
- 不修改链表结点字段，不复制链表对象。

### loadExams

- 第一条有效行必须是精确表头。
- 文件不存在、打不开、表头错误：返回 `Result::FileError`。
- 逐行解析考试编号、名称、日期、九科满分。
- 合法记录调用 `exams.add(...)`，成功后 `++report.examCount`。
- 非法行跳过并 `++report.skippedCount`。
- 重复考试编号跳过并计数。

### loadStudents

- 第一条有效行必须是精确表头。
- 文件级错误返回 `Result::FileError`。
- 合法记录调用 `students.add(...)`，成功后 `++report.studentCount`。
- 重复学号、非法字段跳过并 `++report.skippedCount`。
- 学号作为字符串保存，保留前导零。

### loadScores

- 必须先完成 `loadExams` 和 `loadStudents`。
- 第一条有效行必须是精确表头。
- 通过 `exams.find` 和 `students.find` 校验引用。
- 合法记录调用 `student->scores.add(...)`，成功后 `++report.scoreCount`。
- 未知学号、未知考试、重复成绩、非法分数、超满分、不考科目填数字等跳过并 `++report.skippedCount`。
- 必须整行校验成功后再创建结点；合法的单科缺考通过 `hasScore[i] == false` 表示。

### loadAll

固定顺序：

```text
loadExams → loadStudents → loadScores
```

- 开始时重置 `report`。
- 任意文件级错误立即返回 `Result::FileError`。
- 行级跳过不视为文件级失败，继续加载。
- 不要把文件路径写死为绝对路径，使用传入的 `dataDir` 拼接文件名。

### saveAll

- 将三份数据写回 `dataDir`。
- 建议先写 `.tmp`，检查流状态后再替换原文件。
- 输出格式必须能被同一个加载器重新读取。
- 成功返回 `Result::Ok`，失败返回 `Result::FileError`。
- 不增加额外公共参数。

## 6. 当前样例数据

`data/` 中已有：

```text
exams.txt: 3 条
students.txt: 6 条
scores.txt: 13 条
```

在 PowerShell 7 下运行：

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .\tools\check-fixtures.ps1
```

预期通过：

```text
考试 3、学生 6、成绩 13，跳过 0
正常与异常两组合计 58 条记录判定符合预期，其中异常组跳过 28 条
13 条正常成绩总分符合预期
```

脚本已保存为 UTF-8 BOM；Windows PowerShell 5.1 和 PowerShell 7 均可运行。

## 7. 编译检查

只检查文件模块：

```powershell
$env:Path = "C:\msys64-codex\ucrt64\bin;" + $env:Path
g++ -std=c++17 -Wall -Wextra -Iinclude -fsyntax-only src/fileio.cpp
```

全项目检查要等 C/D 的源文件齐全后再执行。

## 8. B 还需要更新的文档

### `docs/B-接口交接.md`

- 删除“没有收到 model.h、list.h”的过时说明。
- 使用本文第 2 节的最终接口。
- 明确 `loadExams/loadStudents/loadScores` 都接收 `LoadReport&`。
- 明确 `loadScores` 接收 `const ExamList&`。
- 不再保留旧版 `loaded/ignoredBlank/errors` 字段。

### `docs/B-编译运行说明.md`

- 当前不再只有数据包，A 已有 `model.h`、`list.h`、`list.cpp`、`main.cpp`、`ui_input.*`。
- 文件模块归位后与 A 的真实链表实现联调；完整程序链接仍需 C/D 源文件齐全。

## 9. AI 输出要求

AI 每次生成代码后必须列出：

1. 修改了哪些文件；
2. 使用了哪些公共类型和函数；
3. 是否新增公共接口；
4. 如何编译验证；
5. 哪些部分仍需等待其他模块。

不得修改其他人的文件，不得重新定义 `Result`、`LoadReport`、`StudentList`、`ExamList`、`ScoreList` 或九科常量。
