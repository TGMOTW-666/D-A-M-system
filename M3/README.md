# M3 完整实现阶段

本目录放 M3 新增的交付物。基础数据存储模块（单链表、文件加载与保存、校验）仍在 `M2/src`、`M2/tests`。目前包含两部分：

- 特色功能（王子硕负责）：进出配对校验、晚归/未归预警名单、预警名单导出；
- 统计分析（李金金负责，M3 分三次完成，2026-12-27 为第一次）：每日进出人次、某寝室某日进出人次、学生的进出次数与在寝时长。

## 目录

| 文件 | 负责人 | 内容 |
|---|---|---|
| `src/Warning.h` / `Warning.cpp` | 王子硕 | 特色功能：进出配对校验（疑似漏登记）、晚归/未归预警名单、预警名单导出 |
| `src/Statistics.h` / `Statistics.cpp` | 李金金 | 统计分析：每日进出人次、寝室某日人次、学生进出次数与在寝时长（含按日/按月汇总） |
| `tests/feature_test.cpp` | 王子硕 | 特色功能自测，27 项断言 |
| `tests/statistics_test.cpp` | 李金金 | 统计分析自测，45 项断言 |
| `docs/测试用例表-数据存储与特色功能.md` | 王子硕 | 数据存储 + 特色功能测试用例表与结果 |
| `docs/调试记录-数据存储与特色功能.md` | 王子硕 | 8 个真实调试问题及解决过程 |
| `docs/设计报告-数据存储与特色功能.md` | 王子硕 | 设计报告的数据存储与特色功能部分 |

> 李金金负责的统计部分：第二次继续统计模块完善与测试、调试记录，第三次完成统计部分及 M3 整体文档收尾。

## 与主程序的衔接

- `M2/src/MainMenu.cpp` 主菜单第 5 项调用 `featureMenu(records)`。
- `M2/src/MainMenu.cpp` 主菜单第 6 项调用 `statisticsMenu(records)`。
- `M2/src/RecordMenu.cpp` 的登记流程在 `addRecord` 之前调用 `checkPairingBeforeRegister`，有连续同类时提示“疑似漏登记”并询问是否继续。
- 编译主程序时需加 `-I M3/src` 并编入 `M3/src/Warning.cpp`、`M3/src/Statistics.cpp`，完整命令见仓库根 `README.md`。

## 测试

### 特色功能自测（王子硕）

```powershell
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/Warning.cpp M3/tests/feature_test.cpp -o build/feature_test.exe
.\build\feature_test.exe
```

预期 `通过 27 项，失败 0 项`。

### 统计分析自测（李金金，第一次交付）

```powershell
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/Statistics.cpp M3/tests/statistics_test.cpp -o build/statistics_test.exe
.\build\statistics_test.exe
```

在仓库根目录运行，预期 `通过 45 项，失败 0 项`。

## 统计口径（第一次交付）

- **人次**按记录条数计：同一天同一人的多条记录分别计入；每日统计只列出有记录的日期，按日期升序。
- **某寝室某日**：寝室楼、寝室号、日期三者精确匹配；寝室楼为空表示不限楼栋，寝室号为空表示整栋楼。日期严格校验（含闰年和每月天数），非法日期返回 `false`；日期合法但当天无记录返回 `true`、计数为 0。
- **在寝时长**：同一学生的记录先按时间升序（同一时刻按记录编号）排列，只有相邻的“进”紧跟“出”才算一对有效配对，时长 = 出时间 − 进时间（分钟），累计到 `totalMinutes`。连续同类、开头落单的“出”、结尾落单的“进”不计入时长，分别记在 `unmatchedOut`、`unmatchedIn` 里。这样和特色功能的配对口径一致，异常记录不会被强行估算时长。
- **按日/按月汇总**：按进楼日期（`YYYY-MM-DD`）/进楼月份（`YYYY-MM`）归属，跨天或跨月的配对整段计入进楼当天/当月，不拆到午夜两侧；样例数据没有跨天配对，构造用例覆盖了跨天和跨年。
- 统计只读 `RecordList`，不修改原链表、不改变记录内容和文件顺序；`statisticsMenu` 供主菜单调用，选 0 返回上级菜单。
