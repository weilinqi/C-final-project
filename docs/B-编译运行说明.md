
# B 文件模块编译运行说明

本次已补齐 include/fileio.h、src/fileio.cpp，并与仓库中真实 model.h、list.h 对齐。所提供 ZIP 不包含 src/list.cpp、src/main.cpp 或 ui_input.cpp；A 的任务说明称其已存在，需从 A 当前工作副本合并。公共接口以最新《A-给B的AI任务说明.md》为准，仓库旧总说明第 3.3 节需由 A 同步。

## 检查样例

在仓库根目录执行，支持 Windows PowerShell 5.1：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\check-fixtures.ps1
```

PowerShell 7 也可使用：

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .\tools\check-fixtures.ps1
```

脚本已保存为 UTF-8 BOM。上传时使用文件上传，避免网页复制粘贴后丢失 BOM。数据仍按 UTF-8 读取。脚本检查固定样例，不代替 C++ 模块测试。

预期：正常考试 3、学生 6、成绩 13、跳过 0；异常组接受 2、2、4，跳过 8、6、14，共跳过 28；两组总计 58 条记录判定及 13 条正常成绩总分通过。

## 仅检查 B 模块

GCC（开发环境已安装且已加入 PATH 时）：

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -finput-charset=UTF-8 -fexec-charset=UTF-8 -fsyntax-only src/fileio.cpp
```

MSVC，在 Developer PowerShell 中执行：

```powershell
New-Item -ItemType Directory -Force build | Out-Null
cl /nologo /std:c++17 /EHsc /W4 /WX /utf-8 /Iinclude /c src/fileio.cpp /Fo:build/fileio.obj
```

本机实际完成 MSVC 19.52 编译检查（C++17，/W4 /WX），无警告错误；未找到任务说明指定的 C:\msys64-codex\ucrt64\bin\g++.exe，因此未声称执行 GCC 检查。

## 完整程序构建

等待 A 的真实链表和入口以及 C/D 的全部实现合并。在源码全部到齐、确认 src 只包含一个 main 后，GCC 可执行：

```powershell
New-Item -ItemType Directory -Force build | Out-Null
$sources = @(Get-ChildItem -LiteralPath src -Filter '*.cpp' -File | ForEach-Object { $_.FullName })
g++ -std=c++17 -Wall -Wextra -Iinclude -finput-charset=UTF-8 -fexec-charset=UTF-8 @sources -o build/grade_manager.exe
if ($LASTEXITCODE -ne 0) { throw '编译失败' }
.\build\grade_manager.exe
```

从仓库根目录运行，使 data 相对路径正确。完整构建命令尚未在本 ZIP 上验证，因为其他模块实现缺失。

## 实际模块验证及边界

本次使用真实 A 头文件与独立链表测试替身运行 C++ 测试，覆盖正常/异常样例、完整保存重读、两次保存保留备份、UTF-8 BOM/CRLF/前置空白行/无末尾换行、空文件/错误表头/缺失文件、非法内存值保护、保存目录冲突及第三文件锁定后的回滚。测试均通过。测试替身不是 A 的实现，不放入交付包或项目 src。

fileio 使用 C++17 filesystem；未使用禁用容器。出现链接错误时检查 A 的链表实现是否已编译链接、调用方是否已更新到冻结接口。

加载失败时禁止退出自动保存；存在跳过行时先向用户报告。发现 data/.fileio-pending 时按 B-接口交接.md 的同批备份恢复流程处理，不能直接删除标记后覆盖。saveAll 不会自动创建缺失的数据目录。

本次只更改五个授权文件；其他模块联调、内存检测和断电场景仍待完成。
