# 学生成绩管理系统：AI 使用参考

> 用途：组员在调用 AI 前先阅读本文件，明确自己是谁、负责什么、哪些函数和头文件属于自己、什么时候使用其他模块的接口。
>
> 重要说明：本文件不是让 AI 替小组完成项目。数据结构、文件格式、函数接口、统计口径、核心算法和测试数据必须由对应组员设计、讨论并确认。AI 只能辅助解释概念、检查代码、定位编译错误、提出测试思路和做局部修改。

---

## 0. 使用 AI 前先说明身份

每次使用 AI，先复制下面与自己对应的一段。

```text
我是韦林琪，学号 26123347，角色 A（组长）。
我负责架构、数据模型、手写单链表、程序入口、安全输入、代码集成与发布。
我负责的文件是 include/model.h、include/list.h、src/list.cpp、
include/ui_input.h、src/ui_input.cpp、src/main.cpp，
以及汇总头文件 include/service.h、include/ui.h。
本次只在你确认我的角色和文件边界后提供帮助，不要替我修改其他成员的文件。
```

```text
我是刘宇晨，学号 26123346，角色 B。
我负责文件读写、三份数据格式、字段校验、样例数据和编译运行说明。
我负责的文件是 include/fileio.h、src/fileio.cpp，
以及 data/students.txt、data/exams.txt、data/scores.txt。
本次只在你确认我的角色和文件边界后提供帮助，不要替我修改其他成员的文件。
```

```text
我是张梓玥，学号 26123341，角色 C。
我负责学生/考试/成绩的查询、增删改、手写排序、排名、菜单、输入交互和测试用例。
我负责的文件是 include/service_query.h、src/service_query.cpp、
include/ui_menu.h、src/ui_menu.cpp。
本次只在你确认我的角色和文件边界后提供帮助，不要替我修改其他成员的文件。
```

```text
我是吴宇萱，学号 26123339，角色 D。
我负责总分与单科统计、趋势分析、强弱项、HTML/SVG 图表和调试记录。
我负责的文件是 include/service_stat.h、src/service_stat.cpp、
include/chart.h、src/chart.cpp。
本次只在你确认我的角色和文件边界后提供帮助，不要替我修改其他成员的文件。
```

> 硬性要求：第 3 节列出的公共头文件、数据结构、函数名和命名空间就是完整白名单。AI 不得新建其他公共类型、公共函数、公共头文件或全局变量；内部辅助函数必须放在匿名命名空间。如果需要新增公共名称，必须先停下并申请组长确认。

AI 在回答前必须先确认：

1. 使用者是谁、角色是什么。
2. 哪些文件可以修改，哪些只能阅读。
3. 本次要解决的问题是什么。
4. 哪些设计是小组已经确定的，AI 不能擅自更改。
5. 本次会使用哪些公共类型和函数，是否全部来自第 3 节。
6. 是否存在函数名、参数或头文件冲突。

---

## 1. 必须由组员完成的设计

以下内容属于组员的设计责任

| 设计内容 | 主要负责人 | 参与确认 | 说明 |
|---|---|---|---|
| 九科数据模型和字段 | A 韦林琪 | 全员 | `ExamNode`、`StudentNode`、`ScoreNode` 的字段由 A 起草，全组评审 |
| 单链表结构和操作 | A 韦林琪 | B/C/D | 插入、删除、查找、清空、尾指针维护必须由 A 手写并解释 |
| 三份数据文件格式 | B 刘宇晨 | 全员 | 学生、考试、成绩字段和异常数据规则由 B 设计 |
| 数据加载与保存流程 | B 刘宇晨 | A/C/D | 加载顺序、跳过规则、保存备份由 B 负责 |
| 查询、增删改、排序、排名 | C 张梓玥 | A/B/D | 业务规则和排序算法由 C 设计 |
| 菜单和操作提示 | C 张梓玥 | A | 菜单结构、成功/失败提示由 C 设计 |
| 统计口径、趋势、强弱项 | D 吴宇萱 | 全员 | 平均分、及格率、缺考、排名等规则由 D 起草并全组确认 |
| 图表输出格式 | D 吴宇萱 | A/B/C | HTML/SVG 结构和坐标算法由 D 设计 |
| 最终接口和集成 | A 韦林琪 | 全员 | 公共头文件评审、链接、tag 和发布由 A 负责 |
| 正式样例数据和测试用例 | B/C/D | A 汇总 | AI 可以提出测试思路，但实际数据必须由组员确认和生成 |

AI 如果提出新增字段、改函数名、改数据格式或改统计规则，组员必须先提交小组讨论。未经确认，不能直接写入代码。

---

## 2. 头文件由谁负责、什么时候使用

| 头文件 | 具体用途 | 负责人 | 谁使用 | 什么时候使用 |
|---|---|---|---|---|
| `include/model.h` | 九科常量、科目索引、统一 `Result` | A 韦林琪 | 全员 | 所有模块需要九科编号或返回结果时 |
| `include/list.h` | 三个结点和三条手写单链表类 | A 韦林琪 | B/C/D | 加载、查询、排序、统计需要遍历或修改数据时 |
| `include/fileio.h` | 文件加载、保存和 `LoadReport` | B 刘宇晨 | A/C/D | 程序启动加载、退出保存、显示加载结果时 |
| `include/service_query.h` | 学生/考试/成绩的查询、增删改、排序、排名接口 | C 张梓玥 | A/D | 菜单调用业务功能时 |
| `include/service_stat.h` | 统计结果类型和统计函数 | D 吴宇萱 | A/C | 菜单请求总分/单科统计、趋势、强弱项时 |
| `include/chart.h` | HTML/SVG 图表导出接口 | D 吴宇萱 | C | 统计完成后需要生成图表时 |
| `include/ui_input.h` | 安全读取整数和字符串 | A 韦林琪 | C | 菜单读取用户输入、防止非法输入死循环时 |
| `include/ui_menu.h` | 主菜单、功能菜单和操作结果显示 | C 张梓玥 | A | `main.cpp` 进入菜单循环时 |
| `include/service.h` | 汇总 `service_query.h` 和 `service_stat.h` | A 韦林琪 | 需要一次包含全部业务接口时 | 主程序或集成代码使用 |
| `include/ui.h` | 汇总 `ui_input.h` 和 `ui_menu.h` | A 韦林琪 | 主程序 | 主程序需要界面接口时 |

规则：

- 头文件只放声明，不放完整业务实现。
- 其他成员只能使用别人的头文件，不能擅自修改其内容。
- 需要修改公共接口时，由负责人在小组内说明，A 审核后统一修改。
- `service.h` 和 `ui.h` 只做汇总，不写新业务。

---

## 3. 接口冻结：AI 只能使用以下名称

> 本节是全组的接口合同。AI 后续即使参与完整模块搭建，也只能使用这里列出的公共头文件、结构体、类和函数名称。函数实现可以不同，但公共名称和参数不能自行更改。

### 3.0 AI 命名红线

允许新增的内容：

- `.cpp` 内部使用的辅助函数，必须放在匿名命名空间。
- 函数内部的局部变量。
- 不暴露给其他模块的实现细节。

禁止新增或修改的内容：

- 禁止新建其他学生、考试、成绩类，例如 `Student`、`Exam`、`Score`、`StudentManager`、`Database`、`LinkedList`。
- 禁止新建公共工具类，例如 `Utils`、`FileManager`、`Common`。
- 禁止重命名已经约定的结构体、类、函数、参数或命名空间。
- 禁止在头文件中新增未经过组长审核的公共函数。
- 禁止定义同名全局变量或同名全局函数。
- 禁止使用宏来替换约定的函数名或类型名。
- 禁止修改函数参数顺序、参数类型和返回类型。
- 禁止把多个模块的业务实现塞进 `main.cpp`。

如果 AI 认为缺少接口，必须先输出“缺少什么、为什么需要、建议签名”，等待组长和对应负责人确认，不能直接编写。

### 3.1 `include/model.h`

负责人：A 韦林琪。全组只使用以下基础名称。

```cpp
#pragma once
#include <string>

constexpr int SUBJECT_COUNT = 9;
constexpr int ALL_SUBJECTS = -1;

enum SubjectIndex {
    SUB_CHINESE = 0,
    SUB_MATH,
    SUB_ENGLISH,
    SUB_PHYSICS,
    SUB_CHEMISTRY,
    SUB_POLITICS,
    SUB_HISTORY,
    SUB_GEOGRAPHY,
    SUB_BIOLOGY
};

inline const char* const SUBJECT_NAMES[SUBJECT_COUNT] = {
    "语文", "数学", "英语", "物理", "化学",
    "政治", "历史", "地理", "生物"
};

enum class Result {
    Ok,
    NotFound,
    DupId,
    Invalid,
    FileError
};
```

用途：

- `SUBJECT_COUNT`：九科数量。
- `ALL_SUBJECTS`：趋势统计时表示“全部科目/总分”。
- `SubjectIndex`：访问 `score[9]`、`fullScore[9]` 的下标。
- `SUBJECT_NAMES`：输出科目名称。
- `Result`：所有业务和文件函数的统一返回值。

### 3.2 `include/list.h`

负责人：A 韦林琪。AI 不得新建其他链表结点或链表类。

```cpp
#pragma once
#include <string>
#include "model.h"

class ScoreNode {
public:
    std::string examId;
    double score[SUBJECT_COUNT] = {0.0};
    bool hasScore[SUBJECT_COUNT] = {false};
    double total = 0.0;
    ScoreNode* next = nullptr;
};

class ScoreList {
public:
    ScoreList();
    ~ScoreList();
    ScoreList(const ScoreList&) = delete;
    ScoreList& operator=(const ScoreList&) = delete;

    bool add(const std::string& examId,
             const double scores[SUBJECT_COUNT],
             const bool hasScores[SUBJECT_COUNT],
             double total);
    bool remove(const std::string& examId);
    ScoreNode* find(const std::string& examId) const;
    ScoreNode* head() const;
    int size() const;
    void clear();

private:
    ScoreNode sentinel_;
    ScoreNode* tail_;
    int length_;
};

class StudentNode {
public:
    std::string id;
    std::string name;
    std::string className;
    ScoreList scores;
    StudentNode* next = nullptr;
};

class StudentList {
public:
    StudentList();
    ~StudentList();
    StudentList(const StudentList&) = delete;
    StudentList& operator=(const StudentList&) = delete;

    bool add(const std::string& id,
             const std::string& name,
             const std::string& className);
    bool remove(const std::string& id);
    StudentNode* find(const std::string& id) const;
    StudentNode* head() const;
    int size() const;
    void clear();

private:
    StudentNode sentinel_;
    StudentNode* tail_;
    int length_;
};

class ExamNode {
public:
    std::string id;
    std::string name;
    std::string date;
    double fullScore[SUBJECT_COUNT] = {0.0};
    bool included[SUBJECT_COUNT] = {false};
    ExamNode* next = nullptr;
};

class ExamList {
public:
    ExamList();
    ~ExamList();
    ExamList(const ExamList&) = delete;
    ExamList& operator=(const ExamList&) = delete;

    bool add(const std::string& id,
             const std::string& name,
             const std::string& date,
             const double fullScores[SUBJECT_COUNT],
             const bool included[SUBJECT_COUNT]);
    bool remove(const std::string& id);
    ExamNode* find(const std::string& id) const;
    ExamNode* head() const;
    int size() const;
    void clear();

private:
    ExamNode sentinel_;
    ExamNode* tail_;
    int length_;
};
```

固定数据结构名称：

| 名称 | 用途 |
|---|---|
| `ScoreNode` | 保存某学生某场考试九科成绩 |
| `ScoreList` | 保存某学生全部考试的成绩子链 |
| `StudentNode` | 保存一个学生及其成绩子链 |
| `StudentList` | 保存全部学生的主链表 |
| `ExamNode` | 保存考试信息、九科满分和计入状态 |
| `ExamList` | 保存全部考试的主链表 |

AI 不能把它们改成 `Student`、`Exam`、`ScoreRecord`、`Node` 等其他名称。

### 3.3 `include/fileio.h`

负责人：B 刘宇晨。AI 只能实现以下接口，不能自行增加新的加载或保存公共函数。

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

}
```

用途与调用时机：

| 函数 | 用途 | 调用时机 |
|---|---|---|
| `fileio::loadExams` | 读取考试和九科满分 | `loadAll()` 第一步 |
| `fileio::loadStudents` | 读取学生信息 | `loadAll()` 第二步 |
| `fileio::loadScores` | 读取成绩并挂到学生成绩子链 | 考试、学生都加载完成后 |
| `fileio::loadAll` | 按固定顺序加载三份数据 | 程序启动时由 `main.cpp` 调用 |
| `fileio::saveAll` | 保存三份数据 | 退出前或主动保存时由 `main.cpp` 调用 |

### 3.4 `include/service_query.h`

负责人：C 张梓玥。AI 不得另建 `StudentService`、`QueryManager` 等类。

```cpp
#pragma once
#include <string>
#include "list.h"

namespace query {

Result addStudent(StudentList& students,
                  const std::string& id,
                  const std::string& name,
                  const std::string& className);

Result removeStudent(StudentList& students, const std::string& id);

Result updateStudent(StudentList& students,
                     const std::string& id,
                     const std::string& newName,
                     const std::string& newClassName);

Result addScore(StudentList& students,
                const ExamList& exams,
                const std::string& studentId,
                const std::string& examId,
                const double scores[SUBJECT_COUNT],
                const bool hasScore[SUBJECT_COUNT]);

Result updateScore(StudentList& students,
                   const ExamList& exams,
                   const std::string& studentId,
                   const std::string& examId,
                   int subject,
                   double score);

Result deleteScore(StudentList& students,
                   const std::string& studentId,
                   const std::string& examId);

Result queryByStudentId(const StudentList& students,
                        const ExamList& exams,
                        const std::string& id);

Result queryByName(const StudentList& students,
                   const ExamList& exams,
                   const std::string& name);

Result queryByClass(const StudentList& students,
                    const ExamList& exams,
                    const std::string& className);

Result queryByExam(const StudentList& students,
                   const ExamList& exams,
                   const std::string& examId);

Result sortStudentsByTotal(StudentList& students,
                           const ExamList& exams,
                           const std::string& examId,
                           bool ascending);

Result sortStudentsBySubject(StudentList& students,
                             const ExamList& exams,
                             const std::string& examId,
                             SubjectIndex subject,
                             bool ascending);

void rankExam(const StudentList& students,
              const ExamList& exams,
              const std::string& examId);

Result sortStudentsById(StudentList& students, bool ascending);

Result sortStudentsByName(StudentList& students, bool ascending);

void rankExamBySubject(const StudentList& students,
                       const ExamList& exams,
                       const std::string& examId,
                       SubjectIndex subject);

Result addExam(ExamList& exams,
               const std::string& id,
               const std::string& name,
               const std::string& date,
               const double fullScores[SUBJECT_COUNT],
               const bool included[SUBJECT_COUNT]);

Result removeExam(ExamList& exams,
                  const StudentList& students,
                  const std::string& id);

Result updateExam(ExamList& exams,
                  const StudentList& students,
                  const std::string& id,
                  const std::string& newName,
                  const std::string& newDate,
                  const double fullScores[SUBJECT_COUNT],
                  const bool included[SUBJECT_COUNT]);

}
```

这些函数只能在用户选择对应菜单时调用。查询和排名函数负责输出结果；增删改函数返回 `Result` 表示成功或失败。`removeExam` 和 `updateExam` 必须同时接收 `const StudentList&`，用于检查已有成绩并执行删除/修改约束。

### 3.5 `include/ui_menu.h`

负责人：C 张梓玥。

```cpp
#pragma once
#include "list.h"

namespace ui {

void showMainMenu();

bool handleMenuChoice(int choice,
                      ExamList& exams,
                      StudentList& students);

}
```

用途：

- `showMainMenu()`：显示主菜单。
- `handleMenuChoice()`：根据编号调用查询、统计或图表接口；返回 `false` 表示退出。

### 3.6 `include/service_stat.h`

负责人：D 吴宇萱。AI 不得新建其他统计结果类型。

```cpp
#pragma once
#include <string>
#include "list.h"

struct SubjectRate {
    SubjectIndex subject;
    int validCount = 0;
    double averageScore = 0.0;
    double fullScore = 0.0;
    double rate = 0.0;
    double passRate = 0.0;
};

struct ExamStats {
    std::string examId;
    int validCount = 0;
    double averageTotal = 0.0;
    double maxTotal = 0.0;
    double minTotal = 0.0;
    double passRate = 0.0;
    int distribution[5] = {0};
    SubjectRate subjects[SUBJECT_COUNT];
};

struct TrendPoint {
    std::string examId;
    double averageScore = 0.0;
    double rate = 0.0;
    int rank = 0;
};

namespace stats {

void calcExamStats(const StudentList& students,
                   const ExamList& exams,
                   const std::string& examId,
                   ExamStats& out);

int calcSubjectStats(const StudentList& students,
                     const ExamList& exams,
                     const std::string& examId,
                     SubjectRate out[],
                     int maxOut);

int calcStudentTrend(const StudentList& students,
                     const ExamList& exams,
                     const std::string& studentId,
                     int subject,
                     TrendPoint out[],
                     int maxOut);

int calcClassTrend(const StudentList& students,
                   const ExamList& exams,
                   const std::string& className,
                   int subject,
                   TrendPoint out[],
                   int maxOut);

int findWeakSubjects(const StudentList& students,
                     const ExamList& exams,
                     const std::string& examId,
                     double threshold,
                     SubjectRate out[],
                     int maxOut);

void rankProgress(const StudentList& students,
                  const ExamList& exams,
                  const std::string& firstExamId,
                  const std::string& secondExamId);

}
```

用途：

- `SubjectRate`：单科统计结果。
- `ExamStats`：一场考试的总分和九科统计结果。
- `TrendPoint`：趋势图上的一个考试数据点。
- `calcExamStats`：总分统计。
- `calcSubjectStats`：九科统计。
- `calcStudentTrend`：个人趋势；`subject` 传 `ALL_SUBJECTS` 表示总分趋势。
- `calcClassTrend`：班级趋势。
- `findWeakSubjects`：按得分率阈值找强弱科。
- `rankProgress`：比较两场考试的排名变化。

### 3.7 `include/chart.h`

负责人：D 吴宇萱。

```cpp
#pragma once
#include <string>
#include "service_stat.h"

namespace chart {

bool exportTrendHtml(const std::string& filePath,
                     const std::string& title,
                     const TrendPoint points[],
                     int count);

bool exportRadarHtml(const std::string& filePath,
                     const std::string& title,
                     const std::string& studentName,
                     const SubjectRate rates[],
                     int count);

}
```

用途：

- `exportTrendHtml()`：统计数组生成后，导出趋势折线图。
- `exportRadarHtml()`：九科统计结果生成后，导出个人或班级雷达图。

### 3.8 `include/ui_input.h`

负责人：A 韦林琪。C 负责调用，但不能自行改写这几个输入函数。

```cpp
#pragma once
#include <string>

namespace ui {

int readInt(const std::string& prompt, int minValue, int maxValue);
std::string readLine(const std::string& prompt, bool allowEmpty);
void pauseScreen();

}
```

用途：

- `readInt`：菜单、分数等整数输入。
- `readLine`：姓名、班级、考试名称等文本输入。
- `pauseScreen`：结果显示后等待用户继续。

### 3.9 汇总头文件

负责人：A 韦林琪。

```cpp
// include/service.h
#pragma once
#include "service_query.h"
#include "service_stat.h"
```

```cpp
// include/ui.h
#pragma once
#include "ui_input.h"
#include "ui_menu.h"
```

这两个文件只能做汇总，不能写业务实现。

### 3.10 每个源文件允许包含的头文件

| 源文件 | 允许包含 |
|---|---|
| `src/list.cpp` | `list.h`、`model.h` |
| `src/fileio.cpp` | `fileio.h`、`list.h`、`model.h` |
| `src/service_query.cpp` | `service_query.h`、`ui_input.h`、`list.h`、`model.h` |
| `src/ui_menu.cpp` | `ui_menu.h`、`service.h`、`ui_input.h`、`chart.h` |
| `src/service_stat.cpp` | `service_stat.h`、`list.h`、`model.h` |
| `src/chart.cpp` | `chart.h`、`service_stat.h` |
| `src/ui_input.cpp` | `ui_input.h` |
| `src/main.cpp` | `fileio.h`、`service.h`、`ui.h` |

如果 AI 认为需要额外头文件，只能使用 C++ 标准库头文件，不能擅自包含其他人的 `.cpp`。

### 3.11 跨模块调用规则

| 调用方 | 可以调用 | 场景 |
|---|---|---|
| `main.cpp` | `fileio::loadAll/saveAll`、`ui::showMainMenu/handleMenuChoice` | 启动、菜单循环、退出保存 |
| `ui_menu.cpp` | `query::*`、`stats::*`、`chart::*`、`ui::readInt/readLine` | 用户选择菜单后 |
| `service_query.cpp` | `StudentList`、`ExamList`、`ScoreList` 的公开方法 | 查询、增删改、排序、排名 |
| `service_stat.cpp` | `StudentList`、`ExamList`、`ScoreList` 的公开方法 | 读取数据并统计 |
| `chart.cpp` | `ExamStats`、`SubjectRate`、`TrendPoint` | 导出图表 |
| `fileio.cpp` | `ExamList`、`StudentList`、`ScoreList` 的公开方法 | 加载和保存 |

禁止：

- `query` 或 `stats` 直接读写数据文件。
- `fileio` 直接打印业务查询结果。
- `chart` 自己重新遍历链表算统计。
- `main.cpp` 自己实现查询、排序或统计。
- 任何模块直接访问其他 `.cpp` 中的内部辅助函数。

---

## 4. 模块调用顺序

```text
程序启动
  └─ main.cpp
       └─ fileio::loadAll()
            ├─ loadExams()
            ├─ loadStudents()
            └─ loadScores()

菜单循环
  └─ ui::showMainMenu()
       └─ ui::handleMenuChoice()
            ├─ query::...      使用 StudentList/ExamList/ScoreList
            ├─ stats::...      读取 StudentList/ExamList
            └─ chart::...      接收 stats 的统计结果并生成 HTML

程序退出
  └─ fileio::saveAll()
```

调用规则：

- B 加载数据后，C 和 D 才能查询、统计。
- C 和 D 不直接读写文件，统一使用链表中的内存数据。
- D 生成图表前先完成统计，再调用 `chart`。
- A 的 `main.cpp` 只负责总流程，不复制 C/D 的业务实现。
- 任何模块需要其他模块的数据时，先看对方头文件，不要访问对方的 `.cpp` 内部实现。

---

## 5. AI 可以做什么、不可以做什么

### 可以

- 解释 C++ 语法和编译错误。
- 解释某个头文件或函数的用途。
- 检查本人负责的代码是否存在空指针、越界、内存泄漏。
- 帮助定位 `undefined reference` 和 `multiple definition`。
- 提出测试用例和边界条件。
- 在本人负责范围内做局部代码修改建议。
- 帮助检查函数声明与实现是否一致。

### 不可以

- 让 AI 一次性生成整个项目。
- 让 AI 替小组决定数据结构、文件格式或统计口径。
- 让 AI 擅自改公共函数名、参数顺序或返回类型。
- 让 AI 修改其他人负责的文件。
- 直接采用 AI 生成的链表、文件读写或排序代码而不理解。
- 用 AI 伪造提交记录、测试结果或调试过程。

---

## 6. 让 AI 协助时的推荐提问方式

```text
我是韦林琪/刘宇晨/张梓玥/吴宇萱，角色是 A/B/C/D。
我负责的模块是：【填写】。
我只允许修改：【文件列表】。
以下设计已经由小组确定，不允许改动：【数据字段/函数名/文件格式】。

现在请你只帮助我完成以下任务：
【例如：解释这个编译错误 / 检查这个函数边界 / 给出3个测试用例】
不要重写整个项目，不要修改其他模块，不要擅自新增或重命名公共接口。

回答前请先复述：
1. 我的角色和文件边界；
2. 你已经确认的接口；
3. 哪些内容属于小组设计决定，你不会替我改。
```

---

## 7. 最终原则

- 数据结构、文件格式、函数接口和统计规则由组员负责。
- AI 是辅助工具，不是项目设计者和最终决策者。
- 每个成员必须能解释自己提交的函数、边界条件和调试过程。
- 使用 AI 后仍需自己编译、测试、修改并提交代码。
- 发现接口冲突时，先找对应负责人和组长确认，不要让 AI 自行“统一”其他人的代码。
