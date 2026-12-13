# 编译运行说明

## 当前 M1 可以运行什么

本包只有数据与设计材料，没有 `src/main.cpp`、链表实现和业务实现，不能生成完整成绩管理程序。可运行 `tools/check-fixtures.ps1` 验证样例；该脚本使用 PowerShell，不是课程项目实现，不受 C++ 容器限制影响。

检查命令（在本包根目录）：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\check-fixtures.ps1
```

## 源码合并后的编译步骤

环境要求：支持 C++17 的 GCC/MinGW-w64 或 MSVC；所有源码与数据使用 UTF-8。以下命令是供集成使用的编译模板；当前没有源码，也未在本机发现 PATH 中的 g++、clang++、cmake 或 python，因此没有执行完整程序编译。

在仓库根目录（包含 include、src、data）打开 PowerShell，先创建输出目录：

```powershell
New-Item -ItemType Directory -Force build | Out-Null
```

GCC/MinGW-w64 模板（M2 后列出的源文件全部存在时）：

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -finput-charset=UTF-8 -fexec-charset=UTF-8 -I include src/main.cpp src/list.cpp src/fileio.cpp src/service_query.cpp src/service_stat.cpp src/chart.cpp src/ui_input.cpp src/ui_menu.cpp -o build/grade_manager.exe
if ($LASTEXITCODE -ne 0) { throw '编译失败，请检查上方错误' }
.\build\grade_manager.exe
```

MSVC 模板（在 Developer PowerShell 中）：

```powershell
cl /nologo /std:c++17 /EHsc /W4 /utf-8 /Iinclude src/main.cpp src/list.cpp src/fileio.cpp src/service_query.cpp src/service_stat.cpp src/chart.cpp src/ui_input.cpp src/ui_menu.cpp /Fe:build/grade_manager.exe /Fo:build/
if ($LASTEXITCODE -ne 0) { throw '编译失败，请检查上方错误' }
.\build\grade_manager.exe
```

早期骨架只编译已经存在的源文件，并确保所调用函数有实现；不能靠删掉链接报错模块冒充完整构建通过。菜单编号和启动参数由 A/C 定稿，本包不虚构参数。

## 运行与故障定位

- 必须从仓库根目录运行，程序使用相对路径 `data/exams.txt`、`data/students.txt`、`data/scores.txt`。
- 初始化顺序为考试、学生、成绩。正常样例预期成功数分别为 3、6、13，跳过数均为 0。
- 中文乱码时核对源码、数据和终端编码；Windows 控制台可先运行 `chcp 65001`，终端字体也需支持中文。
- 找不到文件时检查当前工作目录；编译器找不到时检查开发环境及 PATH；undefined reference / unresolved external symbol 表示实现未链接或函数签名不一致。
- 异常样例应在独立测试目录加载，避免覆盖演示数据；含错误记录的加载不得触发自动保存。
- 链表实现完成后，使用支持 AddressSanitizer 的编译器与运行环境进行内存检查；是否支持以组员环境为准，本包没有执行 ASan。

## 后续文件模块验收

完成加载器后，将 `docs/样例与验收.md` 的逐行预期与 LoadReport 对照，再执行保存→重新加载比较记录与值（允许 80 写成 80.00）。正常样例检查不替代异常恢复和内存测试。
