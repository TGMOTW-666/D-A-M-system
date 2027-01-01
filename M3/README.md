# M3 完整实现阶段

本目录放 M3 阶段的交付物。基础数据存储模块（单链表、文件加载与保存、校验）仍在 `M2/src`、`M2/tests`；本目录包含特色功能、排序与统计（含 12/28 补充的在寝时长按日/月汇总）、查寝点名的数据层与前端菜单、四个自测程序及阶段文档。12/29 新增查寝点名后端 `DormCheck` 和前端菜单 `DormCheckMenu`，已接入主菜单第 7 项。

## 目录

| 文件 | 内容 |
|---|---|
| `src/Warning.h` / `Warning.cpp` | 特色功能：进出配对校验（疑似漏登记）、晚归/未归预警名单、预警名单导出 |
| `src/SortStats.h` / `SortStats.cpp` | 主链表排序、每日统计、寝室某日统计、学生进出次数与在寝时长、在寝时长按进楼日期/月份汇总、排序统计菜单 |
| `src/DormCheck.h` / `DormCheck.cpp` | 查寝点名数据层：按指定历史时间点还原每名学生在寝/外出/无记录（12/29 新增） |
| `src/DormCheckMenu.h` / `DormCheckMenu.cpp` | 查寝点名前端：菜单、汇总、分类名单、分页与导出（12/29 新增） |
| `tests/feature_test.cpp` | 特色功能自测，27 项断言 |
| `tests/sort_stats_test.cpp` | 排序与统计自测，64 项断言 |
| `tests/stay_summary_test.cpp` | 在寝时长按进楼日期/月份汇总自测，30 项断言（李金金，第二次交付） |
| `tests/dorm_check_test.cpp` | 查寝点名自测，34 项断言（12/29） |
| `docs/测试用例表-数据存储与特色功能.md` | 数据存储 + 特色功能测试用例表与结果 |
| `docs/调试记录-数据存储与特色功能.md` | 8 个真实调试问题及解决过程 |
| `docs/设计报告-数据存储与特色功能.md` | 设计报告的数据存储与特色功能部分 |
| `docs/调试记录-数据查询.md` | 数据查询模块的调试问题、批量测试与界面联调记录（郭昊鑫） |
| `docs/测试用例表-排序统计与主菜单.md` | 排序、统计与主菜单联调测试用例表与结果 |
| `docs/调试记录-排序统计与主菜单.md` | 排序统计与主菜单部分的调试问题及解决过程 |
| `docs/设计报告-排序统计与主菜单.md` | 排序统计与主菜单的设计报告部分 |
| `docs/测试用例表-在寝时长汇总.md` | 在寝时长按日/月汇总的自动测试、界面联调结果（李金金） |
| `docs/调试记录-统计扩展与集成验收.md` | 第二次交付的重复实现清理、口径核对与文档修订记录（李金金） |
| `docs/接口说明-查寝点名.md` | 查寝点名接口、前端接入步骤、导出格式与测试结果（12/29） |
| `docs/测试用例表-查寝点名前端.md` | 查寝点名前端界面联调、EOF、导出与回归测试（12/29） |
| `docs/M3最终验收与交付说明.md` | 第三次交付：交付清单、219 项自测结果、主菜单 1～7 全流程回归、统一口径与遗留边界（李金金，12/29） |

## 与主程序的衔接

- `M2/src/MainMenu.cpp` 主菜单第 5 项调用 `featureMenu(records)`，第 6 项调用 `sortStatsMenu(records, modified)`。
- 排序与统计子菜单第 7 项在原有总时长之后，用 `summarizeStayByDay` / `summarizeStayByMonth` 显示按进楼日期、进楼月份汇总的在寝时长；没有有效配对的学生不打印空表。
- 主菜单排序调用 `M2/src/RecordList.h` 中的 `sortRecords`，在排序统计菜单中排序后会把 `modified` 置为 `true`，退出时自动保存新顺序。
- `M2/src/RecordMenu.cpp` 的登记流程在 `addRecord` 之前调用 `checkPairingBeforeRegister`，有连续同类时提示“疑似漏登记”并询问是否继续。
- 主菜单第 7 项调用 `M3/src/DormCheckMenu.*` 的 `dormCheckMenu(records)`：输入查寝时间后显示在寝、外出、无记录数量，并可分类分页查看或导出结果；前端只读，不修改主链表和 `modified`。
- 编译主程序时需加 `-I M3/src` 并编入 `M3/src/Warning.cpp`、`M3/src/SortStats.cpp`、`M3/src/DormCheck.cpp`、`M3/src/DormCheckMenu.cpp`，完整命令见仓库根 `README.md`。

## 测试

在仓库根目录运行，四个测试程序均使用 C++17 编译：

```powershell
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/Warning.cpp M3/tests/feature_test.cpp -o build/feature_test.exe
.\build\feature_test.exe

g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/Warning.cpp M3/src/SortStats.cpp M3/tests/sort_stats_test.cpp -o build/sort_stats_test.exe
.\build\sort_stats_test.exe

g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/Warning.cpp M3/src/SortStats.cpp M3/tests/stay_summary_test.cpp `
  -o build/stay_summary_test.exe
.\build\stay_summary_test.exe

g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/DormCheck.cpp M3/tests/dorm_check_test.cpp -o build/dorm_check_test.exe
.\build\dorm_check_test.exe
```

预期输出分别为 `通过 27 项，失败 0 项`、`通过 64 项，失败 0 项`、`通过 30 项，失败 0 项` 和 `通过 34 项，失败 0 项`。查寝点名前端菜单的界面联调、分页、导出和回归用例见 [`docs/测试用例表-查寝点名前端.md`](docs/测试用例表-查寝点名前端.md)。

加上 `M2/tests/storage_test.cpp` 的 64 项，全仓库五个自测程序合计 **219 项断言**，最终验收全部通过（退出码 0）。主程序在样例数据副本上完成了主菜单 1～7 只读全流程、四种排序的退出自动保存与回读，以及查寝点名导出；原 `data/records.csv` 未被改写。完整结果、复现命令和注意事项见 [`docs/M3最终验收与交付说明.md`](docs/M3最终验收与交付说明.md)。

## 在寝时长按日/月汇总口径（12/28 补充）

- `StudentStayStat::pairs` 仍只包含相邻的“进 → 出”有效配对；汇总函数不重新配对、不估算缺失时长。
- `summarizeStayByDay` 按配对中“进”的时间取 `YYYY-MM-DD` 归入当天，同一天的多段配对累加分钟数与配对数，结果按日期升序。
- `summarizeStayByMonth` 按“进”的时间取 `YYYY-MM` 归入当月，结果按月份升序。
- 跨天或跨月的配对整段计入进楼当天/当月，不拆到午夜两侧；没有有效配对的学生输出空列表，界面只在有配对时显示汇总表。
- 2026-12-27 第一次交付时曾新增 `Statistics.*` 与 `statistics_test.cpp`；因吕晨扬当晚提交的 `SortStats.*` 已在主菜单第 6 项实现了每日/寝室/学生统计，第二次交付把其中独有的“按日/按月汇总”并入 `SortStats.*`，并删除了重复的 `Statistics.*` 与旧测试，避免两套统计代码并存。详见 [`docs/调试记录-统计扩展与集成验收.md`](docs/调试记录-统计扩展与集成验收.md)。
