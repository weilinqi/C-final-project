# C 的函数实现详解（答辩讲解版）

张梓玥 · 学号 26123341　负责：查询、增删改、手写排序、排名、菜单与输入交互、测试与文档
本文件按「老师问到哪个函数就翻到哪一节」的方式写，每节都有：**函数做什么 → 代码 → 逐行讲解 → 边界 → 可能的追问**。

---

## 0. 30 秒看清全貌

我的模块一共 21 个公共函数，分四层：

```text
用户键盘
   │  ui::readInt / readLine / readScore（A 写的，负责类型/范围/非空）
   ▼
ui_menu.cpp  8 个子菜单 + 格式校验（学号字符集、日期真实性、文本禁用字符…）
   │  收集完所有输入后才调用业务函数
   ▼
service_query.cpp  19 个业务函数（查询 / 增删改 / 排序 / 排名 / 考试维护）
   │  校验 → 修改内存链表 → 返回 Result
   ▼
A 的 list.h 链表（StudentList / ExamList / ScoreList）
   │
   ▼
B 的 fileio（程序启动时加载、退出/菜单 9 时保存）
```

一句话：**菜单层只做「把键盘输入变成合法参数」；业务层只做「校验 + 改链表」；链表与文件都不归我改。**

---

## 1. 我用的数据结构（必须能讲清）

由 A 实现、我调用，三个链表的结构都是：

```text
head() ─► [结点1] ─► [结点2] ─► ... ─► nullptr
              ▲
         sentinel_（哨兵结点，不存数据）
StudentList: 哨兵 + tail_ + length_
StudentNode: id / name / className / scores(ScoreList 子链) / next
ScoreList  : 哨兵 + tail_ + length_（每个学生一条成绩子链）
ScoreNode  : examId / score[9] / hasScore[9] / total / next
ExamNode   : id / name / date / fullScore[9] / included[9] / next
```

三条铁律，我在代码里一直守着：

1. **我不改 `next` 指针**（排序也交给 A 的 `StudentList::sort`）。
2. `find()` 返回的是**结点指针**，我拿到后直接用，不复制结点。
3. 只读的函数一律 `const StudentList&`，只有会改链表的才用非 const 引用。

```cpp
// 只读（不改链表）
Result queryByStudentId(const StudentList& students, const ExamList& exams, const std::string& id);
void   rankExam(const StudentList& students, const ExamList& exams, const std::string& examId);
// 会改链表
Result addStudent(StudentList& students, const std::string& id, ...);
Result sortStudentsByTotal(StudentList& students, const ExamList& exams, const std::string& examId, bool ascending);
```

---

## 2. 统一的返回码

```cpp
enum class Result { Ok, NotFound, DupId, Invalid, FileError };
```

| 返回 | 含义 | 例子 |
|---|---|---|
| `Ok` | 成功 | 正常新增 |
| `NotFound` | 对象不存在 | 学号/考试/成绩记录找不到 |
| `DupId` | 编号重复 | 同一学号已存在、该生该场成绩已存在 |
| `Invalid` | 参数不合法 | 学号有字母、分数超满分、科目越界 |
| `FileError` | 文件问题（B 用） | 我这一层不返回 |

菜单层拿到 `Result` 再翻译成中文提示，所以**业务函数自己决定对错，菜单只负责显示**。

---

## 3. 学生维护（3 个）

### 3.1 `addStudent` — 先校验、再查重、最后才写

```cpp
Result addStudent(StudentList& students, const std::string& id,
    const std::string& name, const std::string& className)
{
    if (!isValidStudentId(id))                           // ① 编号格式
    {
        return Result::Invalid;
    }
    if (!isValidText(name) || !isValidText(className))    // ② 文本格式
    {
        return Result::Invalid;
    }
    if (students.find(id) != nullptr)                     // ③ 查重
    {
        return Result::DupId;
    }
    if (!students.add(id, name, className))               // ④ 真的写进链表
    {
        return Result::DupId;                             // 链表插入失败（内部也查重）
    }
    return Result::Ok;
}
```

**为什么要写 ③ 又写 ④？** ③ 给出准确的 `DupId`；④ 检查链表的返回值（A 的 `add` 自己也会查重），保证「链表说没插进去，我就不说成功」。

**关键校验（`isValidStudentId`）**：1~20 位**纯数字**，允许前导零。

```cpp
bool isValidStudentId(const std::string& id)
{
    if (id.empty() || id.size() > 20) return false;
    for (char c : id)
        if (c < '0' || c > '9') return false;
    return true;
}
```
> 老师可能问「学号 123 算合法吗？」→ 按 B 的数据规范，学号是 1~20 位数字，`123`、`7`、`00000007` 都合法，前导零原样保留。我原来的测试用例写着「123 非法」，M2 已按 B 的规则改成「合法」。

`isValidText`（姓名/班级/考试名称通用）：非空、**不含 `|`（文件字段分隔符）**、不含控制字符、首尾不能是空格/制表符。

### 3.2 `removeStudent` — 删学生就连成绩一起释放

```cpp
Result removeStudent(StudentList& students, const std::string& id)
{
    if (!students.remove(id))
    {
        return Result::NotFound;
    }
    return Result::Ok;
}
```
`StudentNode` 的 `scores` 是 `ScoreList` 类型成员，结点析构时它的析构函数会 `clear()` 整条成绩子链，所以**我只需要删学生结点，成绩自动释放**（这归 A 的链表实现）。测试里断言了「删除后他人成绩子链完整、总分不受影响」。

### 3.3 `updateStudent` — 先校验新值，再改字段

```cpp
Result updateStudent(StudentList& students, const std::string& id,
    const std::string& newName, const std::string& newClassName)
{
    if (!isValidText(newName) || !isValidText(newClassName)) return Result::Invalid;
    StudentNode* student = students.find(id);
    if (student == nullptr) return Result::NotFound;
    student->name = newName;            // 全部校验通过后才写
    student->className = newClassName;
    return Result::Ok;
}
```
> 顺序很重要：**先校验参数，再找对象，最后才写**。这样「参数不合法」和「学号不存在」不会互相掩盖，失败时原数据一定不变（测试有快照对比）。

---

## 4. 成绩维护（3 个，重点）

### 4.1 `addScore` — 九科一次录入，缺考槽位强制归零

```cpp
Result addScore(StudentList& students, const ExamList& exams,
    const std::string& studentId, const std::string& examId,
    const double scores[SUBJECT_COUNT], const bool hasScore[SUBJECT_COUNT])
{
    StudentNode* student = students.find(studentId);
    if (student == nullptr) return Result::NotFound;
    const ExamNode* exam = exams.find(examId);
    if (exam == nullptr) return Result::NotFound;
    if (student->scores.find(examId) != nullptr) return Result::DupId;

    double clean[SUBJECT_COUNT] = {0.0};     // 真正要写进去的分数
    bool   flags[SUBJECT_COUNT] = {false};   // 真正要写进去的有效标记
    double total = 0.0;
    for (int i = 0; i < SUBJECT_COUNT; i++)
    {
        if (!hasScore[i]) continue;                     // ① 缺考：分数归零、标记 false
        if (!exam->included[i]) return Result::Invalid; // ② 该场不考这科，却给了分数
        if (!std::isfinite(scores[i]) || scores[i] < 0.0 ||
            scores[i] > exam->fullScore[i]) return Result::Invalid;   // ③ 超范围/NaN/Inf
        if (std::fabs(scores[i] * 100.0 - std::round(scores[i] * 100.0)) > 1e-6)
            return Result::Invalid;                     // ④ 超过两位小数
        clean[i] = scores[i];
        flags[i] = true;
        total += scores[i];                             // ⑤ 只累计「计入且有成绩」
    }
    if (!student->scores.add(examId, clean, flags, total)) return Result::DupId;
    return Result::Ok;
}
```

三个要点：

1. **不直接用调用方的数组**，而是重新组装 `clean`/`flags`。原因：缺考槽位可能带着垃圾分数（比如菜单没读到的旧值），一律强制 `0` 且 `false`，保证「缺考的分数永远是 0」这个不变量。
2. **总分 = 计入且有成绩的科目之和**，算式就在循环里 ⑤。考核试判 `score[数学]` 不缺考但该场不考数学 → ② 直接判 `Invalid`，防止「不考科目却录了分」。
3. **原子性**：任何一科不合法立刻 `return`，链表上什么都还没写，所以失败必然「不修改」。

**关于两位小数**：`scores[i]*100` 应该是整数，用 `fabs(x - round(x)) > 1e-6` 判断「不是整数」→ 就是超过两位小数。容差 1e-6 是为了避开浮点误差（0.1+0.2 那类）。这和 B 保存文件时的判断口径一致。

### 4.2 `updateScore` — 改成缺考 / 恢复成绩都在它身上

```cpp
Result updateScore(StudentList& students, const ExamList& exams,
    const std::string& studentId, const std::string& examId,
    int subject, double score, bool hasScore)      // 头文件里 bool hasScore = true
{
    StudentNode* student = students.find(studentId);
    if (student == nullptr) return Result::NotFound;
    ExamNode* exam = exams.find(examId);
    if (exam == nullptr) return Result::NotFound;
    ScoreNode* sn = student->scores.find(examId);
    if (sn == nullptr) return Result::NotFound;            // 该生该场没有记录
    if (subject < 0 || subject >= SUBJECT_COUNT || !exam->included[subject])
        return Result::Invalid;                            // 下标越界 / 该场不考这科
    if (hasScore)
    {
        if (!std::isfinite(score) || score < 0.0 || score > exam->fullScore[subject])
            return Result::Invalid;
        if (std::fabs(score * 100.0 - std::round(score * 100.0)) > 1e-6)
            return Result::Invalid;
    }
    if (hasScore) { sn->score[subject] = score; sn->hasScore[subject] = true; }
    else          { sn->score[subject] = 0.0;   sn->hasScore[subject] = false; }
    sn->total = computeTotal(sn);                          // 重算总分
    return Result::Ok;
}
```

- **为什么要有第 7 个参数 `bool hasScore`？** 原来的签名只有 `(subject, score)`，没法表达「把已录入的成绩改成缺考」。和 A 确认后加了 `bool hasScore = true`，**默认值只写在 `.h`，`.cpp` 定义不重复写**（C++ 规定默认实参只能出现一次，否则 `redefinition of default argument` 编译错误）。
- `hasScore = false` 时**忽略传入的 `score`**（哪怕传 99999），统一把该科清零并置 `false`。
- **有效零分**：`hasScore = true, score = 0` 是合法成绩，会正常计入总分。
- **失败不修改**：所有校验都在赋值之前，`sn->total = computeTotal(sn)` 是最后一步，所以任何返回 `Invalid/NotFound` 都不会动数据。测试里用「9 科分数 + 9 个标记 + total 的快照」比对了 8 个失败分支。
- `computeTotal` 只累加 `hasScore[i] == true` 的科目，这就是「缺科总分 = 已录入科目合计」的来源。

### 4.3 `deleteScore`

```cpp
Result deleteScore(StudentList& students, const std::string& studentId, const std::string& examId)
{
    StudentNode* student = students.find(studentId);
    if (student == nullptr) return Result::NotFound;
    if (!student->scores.remove(examId)) return Result::NotFound;
    return Result::Ok;
}
```
删掉成绩结点后，该生该场就可以重新 `addScore`（测试断言了这一点）。

---

## 5. 查询（4 个函数 + 2 个打印辅助）

| 函数 | 扫描方式 | 输出 |
|---|---|---|
| `queryByStudentId` | `students.find(id)` 直接定位 | 该生**全部**考试（`printStudent`） |
| `queryByName` | 遍历链表，`name.find(kw) != npos` 子串匹配 | 所有命中学生 |
| `queryByClass` | 遍历，`className == 目标` 全等匹配 | 该班所有学生 |
| `queryByExam` | 遍历学生，各自 `scores.find(examId)` | **只有这一场**（`printStudentExam`） |

两个打印辅助的分工：

```cpp
// 按学号/姓名/班级查询：打印这个学生的每一条成绩
void printStudent(const StudentNode& student, const ExamList& exams);
// 按考试查询：只打印这一场，缺考打「-」，不考打「不考」，缺科追加说明
void printStudentExam(const StudentNode& student, const ExamNode& exam, const ScoreNode& s);
```

`printStudentExam` 的输出长这样：

```text
学号：20230104  姓名：赵六  班级：计科2302
期中考试（E01）：语文=100 数学=- 英语=110 物理=70 化学=80 政治=60 历史=75 地理=85 生物=90 总分=670（缺科，为已录入科目合计）
```

三个「未找到」的区别（老师说「不准确」的地方）：

| 情况 | 输出 | 返回 |
|---|---|---|
| 学号/姓名/班级没匹配 | `未找到` | `NotFound` |
| 考号根本不存在 | `未找到考试 E99` | `NotFound` |
| 考号存在但没人有该场记录 | `未找到` | `NotFound` |

**我修过的两个 bug**（可以主动讲）：
1. `queryByExam` 原来「外层遍历学生 + 内层又遍历成绩再打印」，20230102 被打印了 3 次 → 改成「每个学生只 `find(examId)` 一次」。
2. 考号不存在那个分支少了 `return`，会打印两次「未找到」并继续往下跑（有解引用空指针的风险）→ 立刻 `return Result::NotFound`。

---

## 6. 排序（4 个函数，全部调用 A 的 `StudentList::sort`）

A 提供的是**稳定插入排序**，我只需要给一个比较器：

```cpp
void StudentList::sort(const std::function<bool(const StudentNode&, const StudentNode&)>& comesBefore);
```

规则（三条很关键）：

1. 比较器必须**严格弱序**：两个元素相等时必须返回 `false`（不能返回 `true`）。
2. 返回 `false` 表示「a 不该排在 b 前面」→ 相等元素保持原相对顺序（稳定）。
3. 我只读结点字段，**指针怎么改是 A 的事**。

### 6.1 按总分排序

```cpp
Result sortStudentsByTotal(StudentList& students, const ExamList& exams,
    const std::string& examId, bool ascending)
{
    if (exams.find(examId) == nullptr) return Result::NotFound;
    students.sort([&](const StudentNode& a, const StudentNode& b)
    {
        const bool ha = a.scores.find(examId) != nullptr;   // 有没有该场记录
        const bool hb = b.scores.find(examId) != nullptr;
        if (ha != hb) return ha;                 // 有记录者排前
        if (!ha) return false;                   // 都没记录：保持原序
        const double ta = totalOf(a, examId);
        const double tb = totalOf(b, examId);
        if (scoreEquals(ta, tb)) return false;   // 同分：保持原序
        return ascending ? (ta < tb) : (ta > tb);
    });
    return Result::Ok;
}
```

- **`ha != hb` 时 `return ha`**：`ha` 为真说明 a 有记录 → a 在前；a 没有 b 有 → 返回 `false` → b 在前。**没有有效值的一律排最后**。
- **同分 `scoreEquals` 返回 `false`** → 稳定，不交换。
- `scoreEquals(a, b) = std::round(a*100) == std::round(b*100)`：把分数换成「分」这个整数再比，避开 0.1+0.2 的浮点坑。

### 6.2 按单科排序

```cpp
Result sortStudentsBySubject(StudentList& students, const ExamList& exams,
    const std::string& examId, SubjectIndex subject, bool ascending)
{
    const ExamNode* exam = exams.find(examId);
    if (exam == nullptr) return Result::NotFound;
    if (static_cast<int>(subject) < 0 || static_cast<int>(subject) >= SUBJECT_COUNT ||
        !exam->included[subject]) return Result::Invalid;      // 下标越界或不考这科
    students.sort([&](const StudentNode& a, const StudentNode& b) {
        const bool ha = hasSubjectScore(a, examId, subject);   // 该科有没有有效成绩
        const bool hb = hasSubjectScore(b, examId, subject);
        if (ha != hb) return ha;
        if (!ha) return false;
        const double sa = subjectOf(a, examId, subject);
        const double sb = subjectOf(b, examId, subject);
        if (scoreEquals(sa, sb)) return false;
        return ascending ? (sa < sb) : (sa > sb);
    });
    return Result::Ok;
}
```

> 注意这里用的是 `hasSubjectScore`（该科**有成绩**），不是「有没有记录」——所以「总分排序看记录，单科排序看该科成绩」。

### 6.3 按学号 / 按姓名

```cpp
Result sortStudentsById(StudentList& students, bool ascending)
{
    students.sort([&](const StudentNode& a, const StudentNode& b) {
        if (a.id == b.id) return false;
        return ascending ? (a.id < b.id) : (a.id > b.id);
    });
    return Result::Ok;
}
```

> **老师可能问**：「人名排序为什么是这个顺序？」→ 直接用 `std::string` 的大小比较，也就是 UTF-8 字节序（等价于 Unicode 码位序）。数据里的顺序是 `张 < 李 < 林 < 王 < 赵 < 陈`，我把它写进了文档和测试断言（`排序：按姓名升序结果正确`）。真实中文排序要拼音排序，本项目不做。

### 6.4 排序之后还能继续用

测试断言了：排序 → 再新增学生 → 删头结点 → 删尾结点 → `clear()`，数量依次 6→7→6→5→0，说明排序后链表指针关系没有损坏。

---

## 7. 排名（2 个函数，只读 + 指针数组 + 跳号）

### 7.1 两类人群口径

```cpp
// 该学生该场是否「完整」：该场所有计入科目都有有效成绩（完整零分也算）
bool isCompleteForTotal(const StudentNode& st, const ExamNode& exam)
{
    const ScoreNode* s = st.scores.find(exam.id);
    if (s == nullptr) return false;
    for (int i = 0; i < SUBJECT_COUNT; ++i)
        if (exam.included[i] && !s->hasScore[i]) return false;
    return true;
}
```

| 用途 | 纳入条件 |
|---|---|
| 总分排名 | `isCompleteForTotal`：该场**计入科目全都有成绩**；**全 0 的完整零分也算** |
| 单科排名 | 该科计入且 `hasScore[subject] == true` |

所以 20230105「全缺考」虽然有一条记录，也不进总排名（会单独列在「成绩不完整，不参与总排名」里）。

### 7.2 为什么用临时指针数组

排名不能改变链表的顺序（用户可能刚排完序来看排名），又要按名次排序输出，所以：

```cpp
const int n = students.size();
const StudentNode** arr = new const StudentNode*[n > 0 ? n : 1];   // 只存指针，不动结点
int cnt = 0;
for (const StudentNode* st = students.head(); st != nullptr; st = st->next)
    if (isCompleteForTotal(*st, *exam)) arr[cnt++] = st;           // 只收合格的人
for (int i = 1; i < cnt; ++i)                                      // 手写插入排序（降序）
{
    const StudentNode* key = arr[i];
    int j = i - 1;
    while (j >= 0 && totalOf(*arr[j], examId) < totalOf(*key, examId))
    {
        arr[j + 1] = arr[j];
        --j;
    }
    arr[j + 1] = key;
}
...
delete[] arr;                                                      // 一定要释放
```

要点：
- **只有指针数组被排序，链表本身一点没动**（测试断言 `排名：总分排名不改变链表顺序`）。
- 填数组时按链表顺序走、插入排序只在严格小于时移动 → **同分的相对顺序就是链表顺序**（稳定）。
- `n > 0 ? n : 1` 避免 `new T[0]` 的边界；`delete[]` 在所有路径执行。

### 7.3 跳号 1、2、2、4 是怎么算出来的

```cpp
int rank = 1;
for (int i = 0; i < cnt; ++i)
{
    const double cur = totalOf(*arr[i], examId);
    const bool tie = i > 0 && scoreEquals(cur, totalOf(*arr[i - 1], examId));
    if (i > 0 && !tie)                       // 与前一名不同分 → 名次跳到 i+1
    {
        rank = i + 1;
    }
    std::cout << "第 " << rank << " 名  " << arr[i]->id << "  " << arr[i]->name
              << "  总分=" << cur;
    if (tie) std::cout << "（并列）";        // 只给后一名标「并列」
    std::cout << "\n";
}
```

手推一遍（E01：1050 / 899 / 899 / 0）：

| i | cur | 与前一名比 | tie | 名次 |
|---|---|---|---|---|
| 0 | 1050 | — | false | 1 |
| 1 | 899 | 不等于 1050 | false | `i+1 = 2` |
| 2 | 899 | 等于 899 | true | 保持 2（标「并列」） |
| 3 | 0 | 不等于 899 | false | `i+1 = 4` |

→ **1、2、2、4**，正是「并列占位、后一名跳号」。小数同分（750.75 三人）走同一公式，得到 1、1、1、4（测试 `小数同分：三人并列后跳号到第 4`）。

### 7.4 单科排名与提示

`rankExamBySubject` 与上面同构，只是纳入条件是 `hasSubjectScore`。它额外处理三种非法情况：

```cpp
if (exam == nullptr) { 输出「未找到考试 <id>」; return; }
if (subject 越界)    { 输出「输入无效」; return; }
if (!exam->included[subject]) { 输出「该场考试不考 <科目>」; return; }
```

---

## 8. 考试维护（3 个）

### 8.1 九科配置校验

```cpp
// 至少一科计入；计入满分 (0,1000] 且最多两位小数；不考科目满分必须为 0
bool isValidExamConfig(const double fullScores[SUBJECT_COUNT], const bool included[SUBJECT_COUNT])
{
    bool any = false;
    for (int i = 0; i < SUBJECT_COUNT; ++i)
    {
        if (included[i])
        {
            any = true;
            if (!std::isfinite(fullScores[i]) || fullScores[i] <= 0.0 || fullScores[i] > 1000.0)
                return false;
            if (std::fabs(fullScores[i] * 100.0 - std::round(fullScores[i] * 100.0)) > 1e-6)
                return false;
        }
        else if (fullScores[i] != 0.0)
        {
            return false;           // 不考科目满分为 0
        }
    }
    return any;                      // 九科全不考 → false
}
```

### 8.2 日期真实性（闰年）

```cpp
bool isValidDate(const std::string& date)
{
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (int i = 0; i < 10; ++i)
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) return false;
    const int y = std::stoi(date.substr(0, 4));
    const int m = std::stoi(date.substr(5, 2));
    const int d = std::stoi(date.substr(8, 2));
    if (y < 1 || m < 1 || m > 12 || d < 1) return false;
    static const int days[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int maxDay = days[m - 1];
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) maxDay = 29;
    return d <= maxDay;
}
```
> 老师可能问：「2024-02-29 合法吗？2000-02-29？1900-02-29？」→ 闰年规则：能被 4 整除但不能被 100 整除，或者能被 400 整除。所以 2024 合法、2000 合法、**1900 不合法**，测试三条都有断言。

### 8.3 删除考试：有成绩就拒绝（含全缺考）

```cpp
bool hasScoreOfExam(const StudentList& students, const std::string& examId)
{
    for (const StudentNode* st = students.head(); st != nullptr; st = st->next)
        if (st->scores.find(examId) != nullptr) return true;   // 有记录就算，含全缺考
    return false;
}

Result removeExam(ExamList& exams, const StudentList& students, const std::string& id)
{
    if (exams.find(id) == nullptr) return Result::NotFound;
    if (hasScoreOfExam(students, id)) return Result::Invalid;   // 拒绝删除
    if (!exams.remove(id)) return Result::NotFound;
    return Result::Ok;
}
```
> **为什么删除要带 `students` 参数？** 因为「这场考试还有没有成绩挂着我」这个信息在学生的成绩子链里，不在考试身上。所以 `removeExam(ExamList&, const StudentList&, id)` 要多传一个只读的学生链表。

### 8.4 修改考试：有成绩时能改什么、不能改什么

| 有成绩时 | 结果 |
|---|---|
| 改名称、改日期 | ✅ 允许 |
| **增加**某科满分（如语文 150 → 200） | ✅ 允许（原始得分和总分不变，D 的得分率按新满分算） |
| **缩小**某科满分 | ❌ `Invalid` |
| 改变某科「计入/不考」状态 | ❌ `Invalid` |
| 无成绩的考试 | ✅ 任意合法配置都能改 |

```cpp
if (hasScoreOfExam(students, id)) {
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        if (included[i] != exam->included[i]) return Result::Invalid;  // 不许改计入状态
        if (fullScores[i] < exam->fullScore[i]) return Result::Invalid; // 不许缩小满分
    }
}
exam->name = newName; exam->date = newDate;      // 全部校验通过后一次写入
for (int i = 0; i < SUBJECT_COUNT; ++i) { exam->fullScore[i] = fullScores[i]; exam->included[i] = included[i]; }
```

---

## 9. 菜单与输入交互

### 9.1 两层校验（这是我被问得最多的）

| 层 | 谁写 | 做什么 |
|---|---|---|
| 第一层：`ui::readInt / readLine / readScore` | A | 类型对不对（`abc` 不是整数）、范围（菜单 0~9、科目 1~9）、非空、分数范围与两位小数、`-` 表示缺考 |
| 第二层：`ui_menu.cpp` 的 `readValid*` | 我 | 业务格式：学号字符集、考试编号字符集、日期真实性、文本里不许有 `|` 和控制字符 |
| 第三层：`service_query.cpp` 的校验 | 我 | 同样的格式再查一遍 + 引用是否存在 + 业务规则（查重、计入状态…） |

**为什么业务层还要再查一遍？** 因为测试会**绕过菜单直接调业务函数**（`tests/c-m2/c-m2.cpp` 就是这么测的）。如果只靠菜单拦，直接调用就能造出非法数据，保存到文件就坏数据了。

```cpp
std::string readValidStudentId(const std::string& prompt)
{
    while (true)
    {
        const std::string id = ui::readLine(prompt, false);
        if (isValidStudentId(id)) return id;
        std::cout << "❌ 输入无效，请重新输入\n";     // 不合法就重问，不会死循环
    }
}
```

### 9.2 成绩输入：`readScore` 的返回值就是 `hasScore`

```cpp
double score = 0.0;
const bool hasScore = ui::readScore("请输入语文成绩（- 表示缺考）：", exam->fullScore[SUBJECT], score);
// hasScore == true  → 有效成绩（含有效零分）
// hasScore == false → 用户输入了 '-'，score 被置 0，表示缺考
```
**所以菜单里根本不需要判断 `-`**，A 的 `readScore` 已经把它翻译成布尔值了；这个布尔值直接就是 `addScore`/`updateScore` 的 `hasScore` 参数。不考的科目我直接 `continue`，**不问也不写**。

### 9.3 输入中断：不在菜单里 catch

`ui::readInt/readLine/readScore` 在输入流结束（比如管道 / Ctrl-D）时抛 `ui::InputEnded`。我**不捕获**，让它一路抛到 `main.cpp`，由 A 统一「进入退出保存流程」。好处是：菜单不会在半路写一半数据，程序也不会崩。测试里断言了「输入未完成时不写入学生记录 / 成绩未录完时不写入记录」。

### 9.4 菜单结构

```text
1 学生信息管理 → 1 新增 2 删除 3 修改 0 返回
2 考试信息管理 → 1 新增 2 删除 3 修改 0 返回
3 成绩信息管理 → 1 新增 2 修改 3 删除 0 返回
4 查询        → 1 学号 2 姓名(模糊) 3 班级 4 考试 0 返回
5 排序        → 1 总分 2 单科 3 学号 4 姓名 0 返回
6 排名        → 1 总分排名 2 单科排名 0 返回
7 统计        → 1 总分统计 2 单科统计 0 返回（调用 D 的 calcExamStats / calcSubjectStats）
8 分析与图表  → 1 个人趋势 2 班级趋势 3 学科强弱项 4 进步与退步榜 5 导出趋势图 6 导出雷达图 0 返回
9 保存数据 / 0 退出 → 由 main.cpp 处理（handleMenuChoice 只分发 1~8）
```

每个子菜单都是 `while (true) { 打印选项; readInt; if (c == 0) return; switch (c) {...} pauseScreen(); }`，所以**能反复操作、能返回上级**。

---

## 10. M3 分析与图表（6 项）

| 子菜单 | 调用的函数 | 我做的事 |
|---|---|---|
| 8.1 个人趋势 | `stats::calcStudentTrend(students, exams, studentId, subject, out[], maxOut)` | 选人、选科目（0=总分，1~9 单科），按日期升序打印得分/得分率/名次 |
| 8.2 班级趋势 | `stats::calcClassTrend(...)` | 选班级、选科目，打印班级平均与得分率 |
| 8.3 学科强弱项 | `calcSubjectStats`（全体）、`calcStudentSubjectRates`（个人）、`calcClassSubjectRates`（班级）、`findWeakSubjects` | 打印九科得分率 + 状态 |
| 8.4 进步退步榜 | `stats::rankProgress(students, exams, 前场, 后场)` | 选两场考试，D 直接打印整张表 |
| 8.5 导出趋势图 | `chart::exportTrendHtml(filePath, title, points, count)` | 收集对象/科目/标题/路径 → 导出 → 反馈完整路径 |
| 8.6 导出雷达图 | `chart::exportRadarHtml` 单组 / 双组重载 | 个人、班级、个人与班级对比三种 |

### 10.1 TrendPoint 的三个约定

```cpp
struct TrendPoint { std::string examId; double averageScore; double rate; int rank; };
```

| `rank` | 含义 | 我的显示 |
|---|---|---|
| `-1` | **无数据**（该场缺考 / 没记录 / 不考） | 打印「无数据」，不打印 0 |
| `0` | 有数据但这类点不算排名（单科点、班级点） | 打印「无排名」 |
| `> 0` | 个人总分在该场的真实名次 | 打印「第 N 名」 |

**这一点很重要**：缺考不能当 0 分显示。`rank == -1` 的点我直接 `continue`，不打印分数。

### 10.2 强弱项状态

```cpp
const char* rateStatusText(const SubjectRate& rate)
{
    if (rate.validCount <= 0 || rate.fullScore <= 0.0) return "无数据";   // 先看有没有人
    if (rate.rate >= 0.9) return "强项";
    if (rate.rate < 0.6)  return "弱项";
    return "普通";
}
```
阈值来自 `docs/M3-公共接口与口径.md`：强项 ≥90%、弱项 <60%、及格线 60%。**先判断 `validCount`，再看得分率**，否则「0 人有效」会被误判成 0% 的弱项。

### 10.3 内存：容量由我按考试数申请，用完释放

```cpp
TrendPoint* newTrendBuffer(const ExamList& exams, int& capacity)
{
    capacity = exams.size();                          // 容量 = 实际考试数
    const int size = capacity > 0 ? capacity : 1;
    return new TrendPoint[size];
}
// 用法
int capacity = 0;
TrendPoint* points = newTrendBuffer(exams, capacity);
const int count = stats::calcStudentTrend(students, exams, studentId, subject, points, capacity);
printTrendPoints(exams, points, count, ...);
delete[] points;                                      // 所有分支都在最后 delete[]（含提前 break 的分支）
```
D 的函数只会填 `min(容量, 实际考试数)` 个点并返回 `count`，我**只按 `count` 读**，不按容量读（未填的位置是未初始化数据）。

### 10.4 导出：成功反馈完整路径，失败给原因

```cpp
const std::string title = ui::readLine("请输入图表标题：", false);
const std::string filePath = ui::readLine("请输入导出文件完整路径（如 out/trend.html）：", false);
const bool exported = chart::exportTrendHtml(filePath, title, points, count);
if (exported) std::cout << "✅ 趋势图已导出：" << filePath << "（" << count << " 个考试数据点…）\n";
else          std::cout << "❌ 导出失败，请检查目录是否存在、是否可写，以及所选对象是否有有效数据\n";
```
- **写文件、HTML 转义、`<svg>` 绘制都在 D 的 `chart.cpp`**；我只负责收集「对象、标题、路径」并反馈结果。
- 双组雷达必须**同一场考试**：先 `students.find(studentId)` 拿到 `student->className`，再分别调 `calcStudentSubjectRates` 和 `calcClassSubjectRates`，两个都成功才导出：

```cpp
const std::string className = student->className;
const int studentCount = stats::calcStudentSubjectRates(students, exams, studentId, examId, studentRates, SUBJECT_COUNT);
const int classCount   = stats::calcClassSubjectRates(students, exams, className, examId, classRates, SUBJECT_COUNT);
if (studentCount <= 0 || classCount <= 0) { 提示; return; }
chart::exportRadarHtml(filePath, title, studentLabel, studentRates, className, classRates, SUBJECT_COUNT);
```

---

## 11. 复杂度与内存一览（老师爱问）

| 操作 | 时间复杂度 | 说明 |
|---|---|---|
| 学生增删改 | O(n) | `find` 是单链表线性查找 |
| 成绩增删改 | O(n) + O(9) | 先找学生 O(n)，再在成绩子链找 O(成绩条数) |
| 四类查询 | O(n) 或 O(n·m) | 按学号 O(n)；按考试 O(n·m)，m = 每人成绩条数 |
| 排序 | O(n²) 最坏 | 底层是 A 的**稳定插入排序**（作业要求手写，不用 `std::sort`） |
| 排名 | O(n) 收集 + O(n²) 插入排序 | 临时指针数组 O(n) 空间，输出后 `delete[]`；链表顺序不变 |
| 内存 | 排名/趋势额外 O(n)，用完 `delete[]` | 不比链表复制结点 |

---

## 12. 老师可能追问的 18 个问题

1. **为什么不用 `std::sort` / `std::vector`？** 课程要求手写链表与排序，不能用 STL 容器和 `std::sort`；我只用了 `std::string`、`iostream`、`cmath` 这类基础库。
2. **为什么排名的插入排序时间复杂度高还要用？** 数据规模是几十个学生；插入排序实现简单、天然稳定（同分保持原序），并且满足「手写排序」的要求。
3. **同分为什么跳号而不是 1,2,2,3？** 这是竞赛/教务的通用规则（并列后留空）；`docs/M2` 与 `M3` 口径统一规定 1,2,2,4，测试里也有断言。
4. **小数同分怎么比较？** `std::round(x * 100)` 换成整数「分」再比，容差 1e-6；避免 80.5 与 80.50 因浮点差异被当成不同分。
5. **为什么排序没有有效值要排最后？** 让有效数据聚在前面，用户第一眼看到的就是有成绩的人；排序规则在文档里写明，并有用例覆盖。
6. **「完整零分」为什么能参加总排名？** 他所有科目都参加了、只是都考了 0 分，成绩是「有效」的，缺考才是「无效」。
7. **缺科的学生为什么不能进总排名？** 总分是可比的才排名；少一科的分总和跟别人比不公平，所以单列「成绩不完整，不参与总排名」。
8. **`hasScore` 是怎么从输入变出来的？** A 的 `ui::readScore` 返回 `bool`：读到 `-` 返回 `false` 并把分数置 0，读到数字返回 `true`（零分也是 `true`）。
9. **一次操作失败会不会改坏数据？** 不会：所有校验在赋值之前，失败直接 `return`；`updateScore`/`addScore` 的测试用快照逐个字段对比过。
10. **`addScore` 为什么要把数组重新拷一遍？** 因为缺考槽位的分数可能是垃圾值，统一归零既保证不变量，也避免「缺考却有分数」的数据被保存。
11. **删除学生时成绩怎么处理？** 成绩是学生结点的成员子链，结点被 `delete` 时它的析构函数会清空子链；测试断言了他人成绩不受影响。
12. **为什么 `removeExam` 要传 `students`？** 「这场考试有没有成绩挂着我」在学生的成绩子链里；只靠考试链表判断不了。
13. **`updateScore` 的默认值为什么写在头文件？** C++ 规定默认实参只能出现一次；写在声明处，定义处再写就会编译报错 `redefinition of default argument`（我在 M2 真踩过）。
14. **菜单里的非法输入为什么不会死循环？** `readInt`/`readValid*` 都是 `while(true)` 读一行 → 不合法就提示「输入无效，请重新输入」→ 继续读；输入流结束时抛 `InputEnded` 退出，不会卡死。
15. **为什么 `InputEnded` 不在菜单里 catch？** 由 `main.cpp` 统一处理「输入结束 → 保存 → 退出」，菜单层不该自己决定程序怎么退。
16. **导出图表时内存会不会漏？** 趋势数组在每条分支末尾都 `delete[]`，D 的导出函数自己管临时文件；测试跑了 4 次导出没有异常。
17. **为什么雷达图缺考的科目显示「无数据」而不是 0%？** `validCount == 0` 说明没人考（或该科不考），不是「考了 0 分」；0 分和缺考是两回事。
18. **怎么保证菜单和业务函数口径一致？** 两层都调同一套 `isValidStudentId / isValidText / isValidExamId / isValidDate`（各有一份实现，规则相同）；业务层的测试绕过菜单直接调，菜单层的测试用脚本输入驱动，两边都断言。

---

## 13. 可以主动讲的 3 个真实 bug（都带修复与回归）

| bug | 现象 | 原因 | 怎么修的 / 怎么被测试抓到 |
|---|---|---|---|
| 按考试查询重复打印 | 20230102 打印 3 次、20230104 打印 2 次 | 外层遍历学生，内层又遍历成绩再打印一次 | 每生只 `find(examId)` 一次；断言 `查询：按考试每个有记录的学生只出现一次` |
| 考试不存在双提示 | 输出两行「未找到」 | `if (exam == nullptr) {打印}` 后面少了 `return` | 立刻 `return Result::NotFound`；断言 `查询：考试不存在只提示一次` |
| 菜单选项 2 不可达 | 点「修改成绩」直接回菜单 | 漏空格写成 `case2:`（普通标签，不是 case 分支） | 改 `case 2:`；菜单测试 4 条修改路径都从选项 2 走，能抓到这类错误 |

---

## 14. 一分钟口播稿（直接背）

> 我负责查询、增删改、排序排名和整个菜单。业务层一共 19 个函数，都遵循「先校验、再查引用、最后才写」的三段式，失败时数据一定不动。
> 成绩这块最关键的约定是：**总分的定义是「计入且有有效成绩的科目之和」**，缺考和有成绩是两回事，缺考槽位的分数会被强制归零；`updateScore` 多了一个 `bool hasScore`，用来把已录的成绩改成缺考。
> 排序我不自己动指针，而是给 A 的稳定插入排序传一个比较器：没有有效值的人排最后、同分保持原序、小数用「乘 100 取整」比较。
> 排名是只读的：我开一个临时指针数组，把「该场所有计入科目都有成绩」的人收集进来，手写插入排序后按「同分并列、后一名跳号」输出 1、2、2、4，链表顺序一点不改，最后 `delete[]`。
> 菜单是两层校验：A 的 `readInt/readLine/readScore` 管类型和范围，我的 `readValid*` 管业务格式，业务函数里还要再查一遍，因为测试会绕过菜单直接调用。
> M3 的分析与图表，趋势、强弱项、进步榜、三种图表导出都接 API 化了，数据由 D 的统计函数给出，我负责选对象、定标题、给路径、反馈结果，并保证缺考显示「无数据」而不是 0 分。
> 测试我写了三套可重复执行的 C++ 测试：业务 318 项、菜单 153 项、集成 60 项，加上数据文件，全部 0 失败。
