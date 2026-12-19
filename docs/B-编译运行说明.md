
# B 编译运行说明（M1）

本阶段是设计冻结，不要求完成 `src/fileio.cpp` 或完整程序编译。仓库中应提交 `include/fileio.h`、数据文件、异常样例、校验脚本和 B 文档；文件读写实现归入后续阶段。

## 检查样例

从仓库根目录执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\check-fixtures.ps1
```

脚本已保存为 UTF-8 BOM，可在 Windows PowerShell 5.1 和 PowerShell 7 中使用。预期结果见 `docs/B-样例与验收.md`。

## 检查公共头文件

在已有 C++17 环境中，用一个只包含头文件的临时源文件检查：

```cpp
#include "fileio.h"
int main() { return 0; }
```

编译时把 `include/` 加入头文件搜索路径。该检查只验证声明能被包含，不代表文件模块已经实现或链接成功。

## M1 不包含的内容

- `src/fileio.cpp` 文件读写实现。
- 完整项目链接和可执行程序。
- 保存失败回滚、ASan、断电恢复等实现测试。
- 全组 `M1` tag；由组长在 A/C/D 设计验收后统一创建。

## 交接提醒

仓库旧版总说明曾出现不带 `LoadReport&` 的旧签名。本 M1 交付以 `include/fileio.h` 和 A 最新任务说明为准，请 A 在全组评审时同步总说明。不要修改 `model.h`、`list.h`、`main.cpp` 或其他成员文件来迁就旧签名。
