# B 接口交接（M1 冻结版）

负责人：刘宇晨（B）。本文件只交付 M1 的公共头文件与数据契约，不把文件读写实现当作本阶段必交内容。

## 1. 公共头文件

路径：`include/fileio.h`

`fileio.h` 只包含 `<string>` 和 `list.h`，使用 A 已定义的 `Result`、`ExamList`、`StudentList`、`SUBJECT_COUNT` 等类型，不重新定义它们。

冻结声明如下：

```cpp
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

`LoadReport` 只有四个计数字段。没有 `loaded`、`ignoredBlank`、`errors` 字段，也没有额外的公共函数或错误字符串参数。

## 2. 三文件契约

- 编码为 UTF-8；允许文件开头 BOM；兼容 LF 与 CRLF。
- 第一条非空行必须是精确表头；后续空白行忽略，不计入成功或跳过记录。
- 使用半角 `|` 分隔字段；字段数必须完全匹配；字段两端 ASCII 空格和制表符可去除。
- 九科顺序固定为：语文、数学、英语、物理、化学、政治、历史、地理、生物。
- 学号是 1～20 位数字字符串，保留前导零；考试编号是 1～20 位字母、数字或下划线。
- `exams.txt` 的满分字段按九科顺序使用 `科目:满分`，用半角分号连接；`-` 表示该场不考该科。
- `scores.txt` 的成绩字段中，数字表示有效成绩，`-` 表示缺考；不考科目只能写 `-`。
- `0` 是有效成绩，不能与 `-` 混同；总分只累加有效且计入考试的科目。
- 考试编号、学号和 `(学号,考试编号)` 分别唯一；重复键跳过，保留第一条有效记录。
- 成绩必须引用已加载的学生和考试；未知引用、非法数字、越过满分或不考科目填数字的记录跳过。
- 固定加载顺序为 `exams.txt → students.txt → scores.txt`。

## 3. 计数与错误

`loadAll` 开始时将报告清零；成功记录分别增加 `examCount`、`studentCount`、`scoreCount`；非法行、重复行和无效引用增加 `skippedCount`。空白行不计数。

文件打不开、表头错误或读流失败返回 `Result::FileError`。行级错误继续读取。文件级失败时，调用方不得自动保存不完整数据；有跳过记录时应先向用户显示报告。

## 4. 保存设计（M2 实现依据）

保存时应写临时文件，检查三个输出流成功后再替换原文件；替换前建立不覆盖旧备份的备份批次，任一替换失败应尽量回滚。输出必须能被同一加载器重新读取，总分不单独写入文件。

是否采用具体备份目录名、恢复标记和跨文件回滚细节，属于实现阶段与 A 的联调事项，M1 只冻结原则。

## 5. 仍需组长确认

- 仓库中的旧《AI开发说明-学生成绩管理系统.md》第 3.3 节曾出现旧函数签名；本次按 A 最新 M1 说明使用带 `LoadReport&` 的五个声明，需 A 同步总说明或在评审时确认。
- M1 暂不提交 `src/fileio.cpp`；文件读写实现归入后续阶段，需与 A 的实际 `list.cpp`、`main.cpp` 联调。
- 具体跳过行提示文本和菜单展示由 C 负责，统计口径由 D 负责。
