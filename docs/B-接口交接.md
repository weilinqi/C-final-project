# B 的接口交接

## 交给 A

目前没有收到 `model.h`、`list.h`，以下是接口建议，不能当成已经与 A 合并的头文件。最终 `include/fileio.h` 由双方对齐现有类型后落地，避免猜测类定义造成冲突。

```cpp
// 示意签名；Result、ExamList、StudentList 由 A 的公共头文件定义。
struct LoadReport {
    int loaded;
    int skipped;
    int ignoredBlank;
    std::string errors;  // 每条包含文件路径、物理行号、错误码、中文原因
};
Result loadExams(const std::string& path, ExamList& exams, LoadReport& report);
Result loadStudents(const std::string& path, StudentList& students, LoadReport& report);
Result loadScores(const std::string& path, const ExamList& exams,
                  StudentList& students, LoadReport& report);
Result saveAll(const std::string& directory, const ExamList& exams,
               const StudentList& students, std::string& error);
```

每次调用加载函数前由函数重置报告。文件完整读取时返回 Ok，即使有行级跳过也通过 report.skipped 告知；文件级失败返回 FileError。saveAll 错误细节写入 error，成功清空。运行时内存分配失败不伪装成普通非法行。

B 需要 A 提供：只读遍历考试及学生节点、按编号查找、插入节点、访问学生的成绩链。函数应传引用，不复制链表；解析成功前由加载器持有临时值，插入成功后所有权交给链表，失败时无泄漏。具体 add 参数及节点成员名以 A 的最终头文件为准。

`StudentNode` 含 `ScoreList` 值成员，因此声明顺序需保证 ScoreList 在 StudentNode 定义前为完整类型；仅前置声明不足以定义值成员。请 A 在头文件依赖设计中处理。

## 交给 C

零分是有效成绩；缺考不是零分；不考不影响完整性。成绩维护同样执行文件规则，避免内存里合法、保存后无法重读。新增学生若没有成绩允许保存；未登记考试成绩与全缺考成绩记录分别显示。重复数据不静默覆盖。加载报告必须可见，文件级失败禁止退出自动保存。

## 交给 D

E01 满分 1050，E02 满分 850，E03 满分 900。张三三个总分为 899、752、750.75，跨考试比较可用得分率，不能直接把总分差解释成进步。E01 张三与林八同分；赵六缺数学；陈七全部缺考。缺科者不参与总排名，不考物理化学的 E02 完整学生仍可排名。

## 本包已补齐的设计约定

精确表头必需；UTF-8；学号 1～20 位数字；考试编号 1～20 位字母/数字/下划线；分数最多两位小数；满分上限 1000；首条有效重复键优先；不考科目不得填数字；全缺考记录合法。这些是 B 的完整提交方案，需随全组 M1 评审统一采用或调整，不能宣称已经由其他成员确认。

## 合并与提交

B 用本人账号在组内仓库提交本包材料，分支建议 `feature/b-fileio`，提交信息可用 `docs(fileio): 明确三文件格式并补充边界样例`。本包不包含仓库地址、成员身份或虚构提交记录。全组 M1 tag 由 A 在各模块设计验收后创建。
