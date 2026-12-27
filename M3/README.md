# M3 完整实现阶段（王子硕负责部分）

本目录放王子硕在 M3 负责的交付物。基础数据存储模块（单链表、文件加载与保存、校验）仍在 `M2/src`、`M2/tests`，本目录是 M3 新增的特色功能和对应文档。

## 目录

| 文件 | 内容 |
|---|---|
| `src/Warning.h` / `Warning.cpp` | 特色功能：进出配对校验（疑似漏登记）、晚归/未归预警名单、预警名单导出 |
| `tests/feature_test.cpp` | 特色功能自测，27 项断言 |
| `docs/测试用例表-数据存储与特色功能.md` | 数据存储 + 特色功能测试用例表与结果 |
| `docs/调试记录-数据存储与特色功能.md` | 8 个真实调试问题及解决过程 |
| `docs/设计报告-数据存储与特色功能.md` | 设计报告的数据存储与特色功能部分 |

## 与主程序的衔接

- `M2/src/MainMenu.cpp` 主菜单第 5 项调用 `featureMenu(records)`。
- `M2/src/RecordMenu.cpp` 的登记流程在 `addRecord` 之前调用 `checkPairingBeforeRegister`，有连续同类时提示“疑似漏登记”并询问是否继续。
- 编译主程序时需加 `-I M3/src` 并编入 `M3/src/Warning.cpp`，完整命令见仓库根 `README.md`。

## 测试

```powershell
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/Warning.cpp M3/tests/feature_test.cpp -o build/feature_test.exe
.\build\feature_test.exe
```

在仓库根目录运行，预期 `通过 27 项，失败 0 项`。
