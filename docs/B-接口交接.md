
# B 文件模块接口交接（修订版）



## 冻结公共接口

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

LoadReport 仅在 fileio.h 定义一次，只有以上四个字段。无额外错误字符串参数或公共函数。所有解析和保存辅助函数均在 fileio.cpp 匿名命名空间。

仓库《AI开发说明》第 3.3 节仍包含旧签名（前两个加载函数没有报告参数，loadScores 考试参数非 const）；本次按 A 最新专门任务说明执行，请 A 同步其总说明及调用方。本次没有修改 A 的文件。

## 公共类型和依赖

直接使用 A 的 Result、ExamList、StudentList、ScoreList、ExamNode、StudentNode、ScoreNode、SUBJECT_COUNT、SUBJECT_NAMES；不重新定义这些类型或常量。使用链表 add/find/head/size，以及节点既有字段。无链表复制，无 STL 容器或 std::sort。

文件操作使用 C++17 std::filesystem（路径、备份、替换）、fstream、固定原生数组；它不作为核心数据容器使用。流使用经典 locale，分数输出固定两位小数。

## 加载行为

- 单独三个加载函数累计传入报告，不重置；loadAll 开始重置报告，按考试→学生→成绩执行。
- loadAll 要求两个目标链表为空，否则 FileError，避免混入旧数据；单文件加载可向已有链表追加，重复键跳过。
- 第一条非空行必须精确匹配表头；允许文件开头 BOM、LF/CRLF、前后空白行、末行无换行。空白行不计数；不支持注释。
- 整行合法后才调用 add。非法记录及重复记录只增加 skippedCount；合法记录增加相应成功计数。
- 保留前导零；分数最多两位小数；满分范围 (0,1000]。零分有效；缺考和不考写 '-'，不考填数字拒绝。
- 文件不存在、表头错误或读取故障返回 FileError。失败前已成功加载的节点及计数保留，不伪装成事务回滚。
- 遇到 FileError，调用方必须禁止自动保存；存在 skippedCount 时，应先报告并由用户明确决定是否保存。saveAll 接口没有加载报告，无法自行推断之前的加载状态。

## 保存、备份与恢复

saveAll 要求目标目录已存在，先校验内存的编号、文本、日期、重复键、引用、科目和数值；不能无损写成两位小数的分数会被拒绝。总分不落盘，重读时重新计算。

1. 创建 `.fileio-pending` 目录作为保存占用及未完成标记；已存在时拒绝保存，loadAll 也拒绝加载该目录。
2. 创建不覆盖旧备份的 `.fileio-backup-N` 批次目录，标记中的 batch.txt 记录批次名。
3. 将三份临时文件写到批次目录，关闭并检查；复制所有已存在的原文件为该批备份。路径是目录、链接等非普通文件时拒绝。
4. 全部准备成功后才逐个替换原文件。中途失败时恢复已经触及的文件，原本不存在的文件撤回。
5. 成功或回滚成功则移除 pending 标记；回滚失败保留标记和备份，返回 FileError。备份批次保留，供人工核对。

这不是三文件原子事务，不保证断电持久性，也不自动跨进程协调单文件加载函数。发现 pending 时，关闭程序，按 batch.txt 找到同批备份，核对并恢复整组三文件后再移除标记；不要混用不同批次的备份。备份目录中的 `.tmp` 是新数据，不能误当旧备份。文件模块不打印菜单或查询结果。

## 与旧文档的差异

本交接及最新 A 任务说明优先：旧数据规范中的“第一物理行表头”、空白行独立计数、逐行错误报告不再属于当前冻结契约；实际为第一非空行表头、四个累计计数。受修改范围限制，本次没有改其他 B 文档或 A/C/D 文件。

## 验证与后续

- MSVC 19.52，C++17、/W4 /WX，真实公共头文件下编译通过。
- 独立测试替身链接运行：正常 3/6/13、跳过 0；异常 2/2/4、跳过 28；保存重读逐字段比较；BOM、CRLF、空行、表头和文件缺失边界均通过。
- 两次保存保留历史备份；非法内存值拒绝且原文件不变；目录冲突、残留标记、第三文件被锁定的回滚路径均通过。
- Windows PowerShell 5.1 脚本检查通过：58 条总记录判定、13 条正常成绩总分。58 是正常与异常两组合计，不是 58 条异常记录。
- 测试替身仅置于独立工作目录，不交付为 A 的链表实现。还需 A 的真实 list.cpp/main.cpp 与 C/D 模块完成全项目联调；没有声称完整程序、ASan 或断电恢复测试通过。
