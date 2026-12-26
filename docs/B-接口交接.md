# B 接口交接（M2）

文件模块负责人为刘宇晨（B）。正式接口为 `include/fileio.h`，实现为 `src/fileio.cpp`。本说明依据 `a37647c` 的实际实现更新，加载、保存和错误处理已在 A 的真实链表与完整应用下补测。

## 1. 公共接口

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

复用 A 的模型和链表类型。`LoadReport` 只有上述四个计数，按真实成功记录和行级跳过累计。

## 2. 实际加载规则

- 编码 UTF-8，可带开头 BOM，兼容 LF/CRLF、空白行和末行无换行。第一条非空行精确匹配表头，空行不计入四个计数。
- 三文件顺序为考试、学生、成绩。整行合法后调用链表 `add`，重复键保留第一条有效记录。
- 学号为 1～20 位 ASCII 数字字符串，前导零有意义。考试编号为 1～20 位 ASCII 字母、数字或下划线，大小写敏感。
- 姓名、班级、考试名称非空，字段两端 ASCII 空格/制表符可去除，拒绝分隔符和控制字符。
- 日期为真实公历 `YYYY-MM-DD`，年份 0001～9999，校验闰年与大小月。
- 九科顺序固定，满分项格式为 `科目:满分`。计入科目满分大于 0、不超过 1000，最多两位小数。至少一科计入，不考科目写 `-`。
- 有效成绩为 0 到该科满分的十进制值，最多两位小数，拒绝正负号、指数、NaN、Infinity 和数字后缀。
- 数字 0 是有效成绩，`-` 表示缺考；不考科目只允许 `-`。全缺考成绩记录可以存在。
- 成绩引用成功加载的学生与考试，`(学号,考试编号)` 唯一。总分在加载时累加有效且计入科目的得分。

## 3. 报告、追加和失败

`loadAll` 清零报告，要求考试与学生链表为空，并检查数据目录中的 pending 标记。依次加载三文件，成功返回 `Ok`；文件级失败停止并返回 `FileError`。此前已成功加载的结点和计数保留。

单文件函数向给定链表追加合法数据并累计报告。重复加载学生文件会把已经存在的学号计入跳过，原结点保持完整。调用者根据需要初始化报告，加载成绩前先准备考试和学生。

行级非法记录跳过并累计 `skippedCount`，文件级错误包括打开失败、表头错误和读流失败。A 的入口根据返回值禁止文件级加载失败后的保存，对行级跳过显示报告并请求用户确认。

## 4. 保存与备份的实际契约

`saveAll` 校验内存中的编号、文本、日期、重复键、引用、满分、分数与标记，拒绝无法按两位小数无损输出的值。目标数据目录应已存在。

1. 创建 `.fileio-pending` 作为占用与未完成保存标记，已存在时拒绝本次保存。
2. 创建独立 `.fileio-backup-N` 批次，`batch.txt` 记录该名称。
3. 将三份新数据写入批次内同名 `.tmp`，检查关闭后的流状态，复制原文件到该批次同名 `.txt`。
4. 全部准备成功后逐份替换目标。已有目标必须为普通文件。
5. 替换失败时尝试恢复已触及文件。恢复状态可确定时清理 pending，存在恢复失败时保留标记。
6. 全部完成返回 `Ok`，失败返回 `FileError`。原始总分缓存不落盘，重读时重新计算。

保存的系统级故障保障范围以实际恢复行为为准。测试覆盖第三文件被锁定后的原文件、备份与标记，任意断电情形尚待专项验证。

pending 的人工核对和恢复步骤见 `B-编译运行说明.md` 第六节，保留批次资料后再操作。

## 5. 与 A/C 的调用衔接

- A 的 `main.cpp` 持有本次数据目录、加载结果和覆盖确认状态，统一执行菜单 9 主动保存和退出保存。
- `saveAll` 只接收链表和目录，调用者使用加载状态决定本次是否可保存。
- C 的维护应在全部校验通过后修改内存，编号、文本、数值、日期和科目标记遵循上述规则，以便可保存并重读。
- C 修改成绩后重算总分，D 使用内存结果统计。分数精度比较采用与保存校验一致的容差。
- 正式构建显式编译 `src/` 中七份 M2 源码。根目录和 `.vscode/` 中同名历史副本可对照正式实现核查。

## 6. 可复现验证

运行 `tools/test-b-m2.ps1`，真实链表文件模块 100 项和完整应用文件流程 29 项检查通过。本次验证由 A 借助 AI 补充并执行，原 B 的历史模块测试记录保留，见 `B-M2测试记录.md`。
