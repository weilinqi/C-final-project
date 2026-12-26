# A 的 M3 当前进度与验收记录

日期为 2026-12-25，基于项目 `7565916` 推进。此记录区分已实际完成的 A 工作和等待成员实现到齐的集成项。

## 1. 已完成

| 任务 | 实际成果 |
|---|---|
| 公共接口和口径协调 | `M3-公共接口与口径.md` 采用总计划的方案，明确 D 应同步的声明、计算和 C 的调用约定 |
| 统一构建 | `tools/build-project.ps1`，Debug/Release、指定编译器、可选静态运行库、运行完整项目 |
| VS Code 入口 | 默认构建和调试完整项目，保留原单文件任务；构建和运行以项目根目录为工作目录 |
| 后续图表源接入 | 检测 `src/chart.cpp`，文件到位后自动加入；当前七份正式源码正常构建 |
| 现有核心回归 | A 的 85 项真实回归通过，覆盖链表/稳定排序/输入/入口保存 |
| 静态分析 | `list.cpp`、`ui_input.cpp`、`main.cpp` 使用 GCC `-fanalyzer` 检查通过 |
| 断点调试 | GDB 批处理实际停在 `main` 并取得调用栈 |
| 独立运行验证 | Release 静态运行库版本仅保留系统 PATH，独立目录中加载、主动保存、退出保存、重启检查通过 |
| 报告与视频准备 | `A-M3报告素材与讲解提纲.md`，覆盖本人实际算法、边界与调试案例 |

## 2. 构建与调试命令

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\build-project.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\build-project.ps1 -Run
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\build-project.ps1 -Configuration Release -StaticRuntime
```

Debug 输出 `build/debug/score.exe`，Release 输出 `build/release/score.exe`。构建使用显式七份正式源文件和实际存在的 `chart.cpp`，编译成功后才替换当前配置的可执行程序。

VS Code 默认构建为“构建完整项目 (GCC)”，首个调试配置为“GCC: 调试完整成绩管理系统”，使用同一构建输出和项目工作目录。当前实际 GCC/GDB 路径为 `C:/msys64-codex/ucrt64/bin/`。

已核对历史同名源码：根目录的 `service_query.cpp`、`ui_menu.cpp` 和 `.vscode/fileio.cpp` 属于正式目录外的文件。统一脚本只引用 `src/` 的显式清单，未引用这些副本；后续归档按正式源码清单核对。

## 3. 实际验证

环境为 Windows、GCC 16.2.0、Windows PowerShell 5.1。完整 Debug 和 Release 静态运行库构建均通过。A 独立回归实际输出如下。

```text
A M2 checks 85, failures 0
```

静态分析使用 `-std=c++17 -Wall -Wextra -Wpedantic -fanalyzer`，三个 A 源文件分别编译为对象并通过。GDB 使用 `--batch --nx -ex start -ex bt -ex quit`，实际命中 `src/main.cpp` 的入口临时断点。

Release PE 依赖检查显示 KERNEL32 与 Windows UCRT 系统库。测试将程序和正常数据复制到独立临时目录，将 PATH 限制为 Windows System32，执行以下流程均通过。

- 回车使用副本的 `data`，正常报告 3 场、6 人、13 条、跳过 0。
- 菜单 9 保存与菜单 0 退出保存成功。
- 重新启动读取副本，成绩数量与跳过数保持一致。

当前仍有 C 模块的扩展汇总头和未使用参数警告，按模块任务处理。GDB 能正常断点，标准库辅助脚本自动加载受到 GDB safe-path 配置限制，记录为当前调试环境的提示。ASan 运行库此前缺失，动态内存泄漏验证仍需具备运行库的环境执行。

## 4. 接续依赖与最终验收

| 待办 | 依赖 |
|---|---|
| 统计新字段、个人/班级结果、双组雷达声明与真实定义 | D 按本轮公共接口文档同步所属头文件和实现 |
| 考试维护、排序/排名、基础统计和特色导出菜单 | C 的业务实现与 D 的数据接口 |
| 真实业务排序及新数组资源释放的集成回归 | C/D 的最终调用到位 |
| 最终图表与全流程保存重启验收 | C/D 正式特色实现和 B 场景数据 |
| 最终 PDF 报告、四人视频、全组贡献与 AI 说明 | 成员齐套材料、C 测试汇总和实际终版 |
| 正式发布包、最终 M3 tag 与提交材料 | 全功能验收和独立目录发布复查 |

当前构建与独立运行结果只覆盖已有功能。最终发布版本应在成员源码到齐后重新构建、验证依赖、检查图表和全部菜单，再创建 M3 tag。

## 5. 本次工作来源

A 根据本轮任务授权借助 AI 整理口径、增加项目构建脚本、调整开发入口并执行验证。核心行为和历史测试结果继续按原提交来源记录。本轮未产生组员尚未提交功能的成功声明，最终测试表按实际结果汇总。
