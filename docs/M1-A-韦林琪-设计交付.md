# M1-A 组长设计交付：韦林琪

> 角色：A（组长）
> 学号：26123347
> 阶段：M1 设计冻结
> 目标：完成总体架构、九科数据模型、手写单链表接口、主程序流程、安全输入和集成规则，为 B/C/D 并行开发提供统一接口。

## 1. A 的 M1 范围

A 在 M1 只负责设计冻结和基础骨架，不替 B/C/D 完成文件层、业务查询和统计图表。

必须完成：

- 建立仓库目录与公共头文件结构。
- 确定九科成绩数据模型。
- 确定学生、考试、成绩三条单链表结构。
- 确定 A 负责的公共函数签名。
- 确定程序启动、菜单循环和退出保存流程。
- 确定模块依赖和接口调用顺序。
- 提供链表、输入、主程序的设计说明。
- 评审 B/C/D 的头文件和函数签名。
- 对 A 自己的模块完成语法检查；跨模块链接在 B/C/D 的头文件和实现归位后检查。

M1 不要求：

- 完成全部查询和排序功能。
- 完成统计和图表功能。
- 完成正式样例数据。
- 完成最终报告和视频。

## 2. A 负责的文件

| 文件 | 用途 |
|---|---|
| `include/model.h` | 九科常量、科目下标、统一结果枚举 |
| `include/list.h` | 学生、考试、成绩结点及手写单链表类 |
| `src/list.cpp` | 单链表操作实现 |
| `include/ui_input.h` | 安全输入接口 |
| `src/ui_input.cpp` | 安全输入实现 |
| `src/main.cpp` | 程序入口和模块调度 |
| `include/service.h` | 汇总 `service_query.h` 和 `service_stat.h` |
| `include/ui.h` | 汇总 `ui_input.h` 和 `ui_menu.h` |

B/C/D 负责的文件：

| 成员 | 文件 |
|---|---|
| B 刘宇晨 | `include/fileio.h`、`src/fileio.cpp`、`data/*.txt` |
| C 张梓玥 | `include/service_query.h`、`src/service_query.cpp`、`include/ui_menu.h`、`src/ui_menu.cpp` |
| D 吴宇萱 | `include/service_stat.h`、`src/service_stat.cpp`、`include/chart.h`、`src/chart.cpp` |

## 3. 总体架构

```text
main.cpp
  ├─ fileio：启动加载和退出保存
  ├─ ui_menu：显示菜单、接收用户功能选择
  │    ├─ service_query：查询、增删改、排序、排名
  │    ├─ service_stat：总分和单科统计、趋势、强弱项
  │    └─ chart：导出 HTML/SVG
  └─ list：所有模块共享的手写单链表
```

依赖规则：

- `main.cpp` 只负责总流程，不实现查询、排序或统计。
- B 只负责文件读写，不打印业务查询结果。
- C 只负责查询、维护、排序、排名和菜单。
- D 只负责统计和图表。
- 所有模块通过头文件调用，不直接访问其他 `.cpp` 的内部函数。
- C/D 不直接读写文件，使用 B 已加载到链表中的数据。

功能模块图：

```mermaid
flowchart TD
    Main[main.cpp 程序入口] --> FileIO[文件加载与保存]
    Main --> UI[菜单与输入]
    UI --> Query[查询/增删改/排序/排名]
    UI --> Stat[统计/趋势/强弱项]
    Stat --> Chart[HTML/SVG 图表]
    FileIO --> List[手写单链表]
    Query --> List
    Stat --> List
    Main --> List
```

## 4. 九科数据模型

九科顺序固定：

```text
0 语文
1 数学
2 英语
3 物理
4 化学
5 政治
6 历史
7 地理
8 生物
```

`model.h` 提供：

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

字段含义：

| 名称 | 用途 |
|---|---|
| `SUBJECT_COUNT` | 九科数量 |
| `ALL_SUBJECTS` | 趋势统计时表示总分/全部科目 |
| `SubjectIndex` | 九科数组下标 |
| `SUBJECT_NAMES` | 控制台、文件和图表显示科目名称 |
| `Result` | 统一返回成功、未找到、重复、非法和文件错误 |

## 5. 单链表数据结构

### 5.1 成绩子链表

```cpp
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
```

### 5.2 学生链表

```cpp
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
```

### 5.3 考试链表

```cpp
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

数据结构关系：

```mermaid
flowchart LR
    StudentList --> StudentNode
    StudentNode --> ScoreList
    ScoreList --> ScoreNode
    ExamList --> ExamNode
    ScoreNode -. 使用 examId 对应 .-> ExamNode
```

设计说明：

- `StudentNode.scores` 使用值成员，删除学生时自动调用 `ScoreList` 析构。
- 一场考试有成绩记录时创建一个 `ScoreNode`；其中缺考科目用 `hasScore[i] == false` 表示，有效零分用 `hasScore[i] == true && score[i] == 0` 表示。没有该场记录的学生可以不创建结点。
- `ExamNode.included[9]` 表示某场考试是否包含某科。
- `ScoreNode.hasScore[9]` 表示学生该科是否有有效成绩。
- `ScoreNode.total` 由业务层按小组确认的规则计算。

## 6. 手写单链表实现规则

每一级链表统一使用哨兵结点和尾指针：

```text
sentinel_ -> 第一个实际结点 -> ... -> 最后一个结点 -> nullptr
tail_ 指向最后一个实际结点
length_ 记录实际结点数量
```

构造：

```cpp
ScoreList::ScoreList() : tail_(&sentinel_), length_(0) {}
```

删除结点顺序：

1. 找到待删除结点的前驱。
2. 修改 `prev->next`，先接链。
3. 如果删除尾结点，更新 `tail_ = prev`。
4. 最后 `delete` 当前结点。
5. 更新 `length_`。

禁止先 `delete` 再读取 `next`。

清空逻辑：

```cpp
ScoreNode* cur = sentinel_.next;
while (cur != nullptr) {
    ScoreNode* next = cur->next;
    delete cur;
    cur = next;
}
sentinel_.next = nullptr;
tail_ = &sentinel_;
length_ = 0;
```

拷贝规则：

- 所有持有裸指针的链表类禁用拷贝构造和拷贝赋值。
- 不允许按值返回链表。
- 如果业务函数需要访问链表，通过引用或指针传递。

## 7. 安全输入接口

`ui_input.h`：

```cpp
#pragma once
#include <string>

namespace ui {

int readInt(const std::string& prompt, int minValue, int maxValue);
std::string readLine(const std::string& prompt, bool allowEmpty);
void pauseScreen();

}
```

职责：

| 函数 | 用途 |
|---|---|
| `readInt` | 读取指定范围整数，非法输入重新提示 |
| `readLine` | 读取一行文本，处理空输入 |
| `pauseScreen` | 结果显示后等待用户继续 |

M1 先完成这三个函数，C 的菜单直接调用，不重复实现输入逻辑。

## 8. 主程序流程

`main.cpp` 结构：

```cpp
int main() {
    std::string dataDir = ui::readLine("请输入数据目录（直接回车使用 data）：", true);
    if (dataDir.empty()) dataDir = "data";
    ExamList exams;
    StudentList students;
    LoadReport report;

    Result loadResult = fileio::loadAll(dataDir, exams, students, report);
    const bool canSave = (loadResult == Result::Ok);
    // 显示加载结果与跳过记录数；文件级失败时提示且禁止自动保存。

    bool running = true;
    while (running) {
        ui::showMainMenu();
        int choice = ui::readInt("请选择：", 0, 99);
        running = ui::handleMenuChoice(choice, exams, students);
    }

    if (!canSave) return 1;
    if (report.skippedCount > 0 &&
        ui::readLine("确认保存？输入 YES 继续：", true) != "YES") return 0;
    return fileio::saveAll(dataDir, exams, students) == Result::Ok ? 0 : 1;
}
```

实际编码时：

- `main.cpp` 需要包含 `fileio.h`、`service.h`、`ui.h`。
- `handleMenuChoice` 返回 `false` 时退出。
- 退出前保存数据。
- 加载失败要提示，但不能直接崩溃。
- 用户选择包含三份数据文件的目录；直接回车使用 `data/`。
- 文件级加载失败禁止自动保存；跳过记录时需用户明确确认后再保存。
- 不把查询、排序或统计代码复制进 `main.cpp`。

## 9. 跨模块接口冻结

B 必须提供：

```cpp
namespace fileio {
Result loadAll(const std::string& dataDir,
               ExamList& exams,
               StudentList& students,
               LoadReport& report);

Result saveAll(const std::string& dataDir,
               const ExamList& exams,
               const StudentList& students);
}
```

C 必须提供 `service_query.h` 和 `ui_menu.h`：

- `service_query.h` 负责学生、考试和成绩的查询、增删改、排序及排名。
- 新增函数包括 `sortStudentsById`、`sortStudentsByName`、`rankExamBySubject`、`addExam`、`removeExam`、`updateExam`。
- `removeExam` 和 `updateExam` 必须接收 `const StudentList& students`，用于检查是否已有成绩。
- 完整函数签名以 `AI开发说明-学生成绩管理系统.md` 第 3.4 节为唯一白名单。

C 的菜单接口：

```cpp
namespace ui {
void showMainMenu();
bool handleMenuChoice(int choice,
                      ExamList& exams,
                      StudentList& students);
}
```

D 的统计函数接收 `const StudentList&` 和 `const ExamList&`，不能修改链表。

所有公共接口必须经过 A 评审，不能个人擅自改名或改参数。

## 10. M1 集成检查

### 10.1 跨模块链接的后续检查

成员可先提交函数空壳以检查接口，例如：

```cpp
Result fileio::loadAll(...) {
    return Result::Ok;
}
```

空壳实现只用于接口联调。课程 M1 的验收重点是场景、数据格式、模块图和样例数据；完整链接属于后续集成检查。

### 10.2 编译检查

```powershell
$sources = Get-ChildItem src\*.cpp | ForEach-Object FullName
g++ -std=c++17 -Wall -Wextra -Iinclude @sources -o score.exe
```

### 10.3 接口冲突检查

出现 `undefined reference`：

- 检查函数是否已实现。
- 检查头文件声明和 cpp 定义是否同名、同参数、同命名空间。

出现 `multiple definition`：

- 检查两个 cpp 是否定义了同一个全局函数或全局变量。
- 检查头文件是否误写函数实现。

## 11. A 的 M1 验收清单

- [x] `docs/`、`include/`、`src/`、`data/` 目录结构明确。
- [x] 九科顺序和数组下标确定。
- [x] `model.h` 的类型和名称确定。
- [x] `list.h` 的结点、链表类和函数签名确定。
- [x] 学生、考试、成绩三条链表的职责说明完成。
- [x] 删除顺序、尾指针、析构和禁止拷贝规则说明完成。
- [x] `ui_input.h` 接口确定。
- [x] `main.cpp` 调用流程确定。
- [ ] B/C/D 的头文件和函数签名完成评审。
- [x] A 的链表和输入模块完成单独语法检查。
- [ ] 组内确认接口不再随意改名。
- [ ] 完成后打 `M1` tag。

## 12. A 在 M1 的提交顺序

```text
1. chore: 创建 M1 文档和项目目录
2. feat(model): 冻结九科数据模型和结果枚举
3. feat(list): 冻结学生、考试和成绩单链表接口
4. feat(ui): 冻结安全输入接口
5. feat(app): 增加主程序调度骨架
6. docs: 完成模块关系图、数据模型图和接口评审
```

## 13. 交接给 B/C/D 的注意事项

给 B：

- `data/*.txt` 的格式必须与 `list.h` 字段一致。
- 先加载考试，再加载学生，最后加载成绩。
- 不要把文件加载逻辑写进 `main.cpp`。

给 C：

- 菜单只能调用 `query::*`，不直接操作文件。
- 查询、排序、排名函数使用 A 的链表公开方法。
- 输入统一调用 `ui::readInt/readLine`。

给 D：

- 统计函数只读链表，不修改成绩。
- 图表读取 D 自己产生的统计结构，不重新读文件。
- 统计口径先形成说明，再实现代码。

## 14. M1 完成定义

A 的 M1 完成，不是“所有代码写完”，而是：

- 公共类型和函数名已冻结。
- 数据结构关系已画清楚。
- 链表删除和析构规则已说明。
- 主程序流程已确定。
- B/C/D 能拿着头文件开始并行写代码。
- A 的模块能完成单独语法检查；跨模块链接待成员实现归位后验证。
- 全组评审通过并打 `M1` tag。
