# B 文件模块 M2 测试记录

## 环境与范围

- C++17，MSVC 19.52，/W4 /WX。
- 编译使用所提供仓库的真实 include/model.h、include/list.h。
- 所提供仓库压缩包不含 src/list.cpp、src/main.cpp；下列模块运行测试用与 list.h 公开签名一致的临时测试替身，不属于项目文件，也不能替代真实链表集成测试。
- 样例脚本由 Windows PowerShell 5.1.26100.10248 执行。

## 实际结果

| 验证 | 结果 | 实际观察 |
|---|---|---|
| MSVC 编译 fileio 模块及测试程序，/W4 /WX | 通过 | 无警告、无编译错误 |
| 正常样例加载 | 通过 | 考试 3、学生 6、成绩 13、跳过 0 |
| 异常样例独立加载 | 通过 | 考试 2、学生 2、成绩 4、跳过 28 |
| 保存后重新加载 | 通过 | 三类记录、前导零、小数、九科分数、缺考标记逐字段相同 |
| 重复保存及备份 | 通过 | 保留两个独立备份批次，未覆盖旧备份 |
| 文件边界 | 通过 | BOM、CRLF、前置空白行、末行无换行、仅表头合法；空文件/错误表头/缺文件返回错误 |
| 保存异常 | 通过 | 非法内存值拒绝且原文件不变；目标冲突拒绝；第三文件被锁定时回滚前两文件并保留 pending 标记 |
| 样例脚本 | 通过 | 正常+异常合计判定 58 条，其中异常组 36 条；核对 13 个正常成绩总分 |

58 是正常与异常两组脚本判定记录总数，不是异常记录数，更不是 C++ 加载器测试数量。

## 可复现实测命令

仓库根目录运行：

~~~powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\check-fixtures.ps1
~~~

本次脚本实际结尾：

~~~text
PASS: 58 record decisions and 13 normal totals verified. This is a fixture check, not a C++ implementation test.
~~~

C++ 模块测试由临时 test.cpp 和 list 测试替身执行，不交付至仓库 src/tests；真实 list.cpp、main.cpp 合并后须在项目中复跑并记录 commit。未测试断电原子性、ASan 或完整应用菜单。
