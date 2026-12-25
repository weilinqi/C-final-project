# B 编译运行说明（M2）

项目使用 C++17，核心链表、文件加载保存和菜单均通过正式 `src/` 源文件构建。本次补充基于 `a37647c`，在 A 的 Windows 环境使用 MinGW-w64 GCC 16.2.0、Windows PowerShell 5.1 验证。

## 1. 编译器与工作目录

在项目根目录打开 PowerShell。当前电脑的 GCC 路径如下。

```powershell
$env:Path = 'C:\msys64-codex\ucrt64\bin;' + $env:Path
g++ --version
```

其他电脑可使用已配置到 PATH 的 GCC。文件模块测试脚本支持通过 `-Compiler` 指定编译器。

## 2. 完整 M2 程序构建

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/list.cpp src/fileio.cpp src/service_query.cpp src/service_stat.cpp src/ui_input.cpp src/ui_menu.cpp src/main.cpp -o score.exe
.\score.exe
```

正式文件模块是 `src/fileio.cpp`。编译源文件显式列出，根目录和 `.vscode/` 中历史副本可作为历史参考。现有 `.vscode/run-cpp.ps1` 采用单文件构建，完整应用使用上方七文件命令。

当前完整构建通过，C 的代码产生两类已有警告，包括 `bits/stdc++.h` 的 `#include_next` 扩展和未使用参数。考试管理、排序、排名、统计四个菜单仍显示待实现，后续由 C 补齐。D 的基础统计可单独运行测试。

## 3. 数据目录和日常操作

- 启动后输入包含 `exams.txt`、`students.txt`、`scores.txt` 的数据目录，直接回车使用项目 `data/`。
- 正常样例加载报告为考试 3、学生 6、成绩 13、跳过 0。
- 主菜单 9 主动保存，0 退出并保存，两者都写入本次选择的目录。
- 发生行级跳过时，首次保存需输入 `YES`。取消或输入结束将取消该次保存，成功保存后本轮后续保存沿用已确认状态。
- 文件级加载失败时保存禁用，先修复文件或恢复数据，再启动程序。
- 建议试运行时使用样例副本。退出保存也会写文件并形成备份批次。

三文件格式、数值和恢复契约见 `B-接口交接.md`。

## 4. 可重复执行的真实文件模块与应用测试

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-b-m2.ps1
```

指定编译器的方式如下。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-b-m2.ps1 -Compiler 'C:\msys64-codex\ucrt64\bin\g++.exe'
```

脚本先将真实 `src/list.cpp`、`src/fileio.cpp` 和 `tests/b-m2.cpp` 编译链接，再编译完整应用并执行入口与真实菜单测试。每次使用 `build/b-m2-tests/<随机批次>/` 下独立数据副本，检查前后原始样例哈希。

本次实际结果为以下两行。

```text
B M2 checks 100, failures 0
B application checks 29, failures 0
```

输出中 `Evidence directory` 指向本次证据目录，包含模块汇总、应用汇总、各进程的标准输出与错误输出、测试数据和备份状态。验证失败时脚本报错并保留该批次资料。

Windows 专属第三文件占用测试使用 C++ 的 Win32 文件共享锁，测试结束关闭句柄；其他平台记录该项跳过。上述数量为本次 Windows 执行结果。

## 5. 其他已有验证

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\check-fixtures.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-a-m2.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-d-m2.ps1
```

样例脚本检查 58 条样例记录判定和 13 条正常成绩总分。A 的独立入口测试与 D 的统计测试分别由对应脚本执行。

## 6. 保存备份与恢复

保存批次存于数据目录下的 `.fileio-backup-N/`，其中三份同名 `.txt` 是原文件备份，`.tmp` 是本次尚待替换的输出。`.fileio-pending/batch.txt` 写明对应备份批次。

正常成功后 pending 标记清理。中途失败时函数尝试恢复被触及的文件，无法确定恢复成功时保留 pending，随后加载与保存会返回 `FileError`。

遇到 pending 时按以下顺序处理。

1. 关闭正在使用该目录的成绩管理程序，解除文件占用，保留当前文件、备份、临时输出及标记。
2. 读取 `batch.txt`，确定对应批次，逐份核对当前文件与该批次原文件备份。部分准备阶段可能只生成部分备份，需要结合实际状态检查。
3. 若当前文件不一致，按核对后的备份恢复相互匹配的三文件数据集。保留一份恢复前副本便于追溯。
4. 确认三文件内容与引用完整后清除对应 pending 标记，再重新加载验证计数与关键字段。
5. 校验通过后继续正常操作，旧备份保留用于追溯。

本次第三文件锁定测试确认，文件内容均已回到原始值时仍可能保留 pending，因为对被锁定文件的恢复尝试返回失败。测试核对三份原始字节后清理自己的测试标记，再保存成功。

## 7. 补充工作来源

B 原有文件实现由本人提交。本次可复现测试与文档由 A 根据组内交接需求借助 AI 补充，在 A 的真实 GCC 环境执行，详细结果见 `B-M2测试记录.md`。
