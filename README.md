# D-A-M-system 宿舍进出信息管理系统

面向高校宿舍管理员的单机命令行信息管理系统。宿管把学生每次进、出宿舍楼的情况登记成记录，系统将记录保存在 CSV 文件中，并支持按人、寝室、日期查询和统计，为晚归、夜不归宿核查提供依据。

- 开发语言：C++17（MinGW-w64 g++）
- 核心数据组织：单链表
- 数据存储：UTF-8 编码的 CSV 纯文本文件，不依赖数据库和第三方库
- 交互方式：Windows 命令行键盘菜单
- 设计规模：千条量级，面向单栋或数栋宿舍一个学期的进出记录
- 范围边界：单机单用户，不联网、不对接真实门禁硬件、不做多用户权限、不做图形界面

## 当前进度

| 阶段 | 计划交付 | 当前状态 |
| --- | --- | --- |
| M1 设计阶段 | 场景定义书、数据文件格式说明、功能模块图、样例数据 | 已完成，已有 `M1-功能模块图`、`M1-场景定义书`、`M1-数据文件格式说明`、`M1-数据查询功能模块图` 标签 |
| M2 基础实现阶段 | 单链表、文件加载与保存、基础查询和增删改 | 已完成：单链表、文件加载/保存、主菜单、按姓名/学号查询、登记/修改/删除/查看，存储模块 64 项自测通过 |
| M3 完整实现阶段 | 全部功能、测试用例、调试记录、设计报告 | 已完成并通过最终验收：查询入口补全，特色功能、排序与统计、查寝点名均已接入；存储自测 64 项、特色功能自测 27 项、排序统计自测 64 项、在寝时长汇总自测 30 项、查寝点名自测 34 项全部通过（共 219 项）。12/28 补充学生统计按进楼日期/月份查看在寝时长汇总；12/29 查寝点名前端菜单接入完成，第三次交付完成主菜单 1～7 全流程回归和文档汇总；测试用例表、调试记录和设计报告已齐，详见 [`M3/docs/M3最终验收与交付说明.md`](M3/docs/M3最终验收与交付说明.md) |

> 程序入口为 `M2/src/main.cpp`，编译后得到 `build/DAM.exe`：启动时输入数据文件路径（直接回车使用 `data/records.csv`），进入主菜单后可查询、登记/修改/删除记录、保存、另存为、使用特色功能、排序与统计、查寝点名，退出时有修改会自动保存。查询、特色功能、排序与统计、查寝点名分别位于主菜单第 1、5、6、7 项；第 6 项 → 7（按学生统计）会同时显示该生按进楼日期、进楼月份汇总的在寝时长。
>
> 仓库标签：M1 阶段已有 `M1-*` 系列标签；M2、M3 的标签在对应阶段收尾后补打。

## 功能规划

按《场景定义书》v1.0，系统规划的功能如下：

- 菜单交互：主菜单顶部显示当前数据文件、记录数和保存状态；主菜单循环、键盘选择、成功/失败/未找到提示、退出时自动保存。
- 进出登记：录入学号、姓名、性别、学院、寝室楼、寝室号、进出类型、时间、事由、值班人，自动生成 `R0001` 形式的唯一编号；连续两次“进”或“出”时提示疑似漏登记。
- 信息查询：按学号、姓名、寝室号、时间段及组合条件查询，无结果时提示“未找到满足条件的记录”。
- 数据维护：按记录编号删除（链表不断链）、按记录编号修改、查看全部记录。
- 排序：按时间、学号、寝室号排序（只调整节点顺序，不改变记录内容）。
- 统计分析：每日进出人次、寝室进出人次、学生进出次数与在寝时长、晚归/未归人数。
- 特色功能：进出配对校验、晚归/未归预警名单、加载容错与 `errors.log`。
- 数据存储与持久化：启动加载、运行中保存/另存为、退出自动保存；单链表尾插、按编号查找/删除/修改/清空。

当前已实现：

- `Record` 结构按 CSV 的 11 个字段定义。
- `RecordList` 单链表支持尾插、按编号查找、删除、修改、清空和下一条编号计算。
- `loadFromFile` 支持 UTF-8 BOM、LF/CRLF、CSV 引号转义、字段校验、错误行隔离和 `errors.log`。
- `saveToFile` 按链表顺序写回 CSV，UTF-8 无 BOM、LF 换行，先写临时文件再替换目标文件；Windows 下支持中文和带空格的路径。
- 主程序启动时选择数据文件，提供主菜单、保存、另存为和退出自动保存。
- 数据查询支持按姓名（模糊匹配）、学号（精确匹配）、学号前缀、宿舍号、性别、日期范围和在寝状态查找，支持多条件组合、按学号排序上次结果、导出上次结果和按宿舍统计，结果分页显示。
- 记录管理支持登记（字段校验、自动编号）、修改、删除（删除前确认）和查看全部。
- 特色功能支持进出配对校验、晚归/未归预警名单与导出。
- 主菜单排序支持按时间升序/降序、学号升序、寝室号升序调整主链表节点顺序；统计支持每日进出人次、某寝室某日进出人次、某学生进出次数与在寝时长、晚归/未归人数；学生统计还可按进楼日期、进楼月份汇总在寝时长（12/28 补充）。
- 查寝点名支持按指定时间点显示在寝、外出、无记录人数，分类分页查看学生名单和全部明细，并可导出 CSV 结果（12/29 补充）。
- 存储自测、特色功能自测、排序统计自测、在寝时长汇总自测和查寝点名自测分别覆盖主样例、错误样例、保存回读、链表操作、CSV 边界、中文路径、预警规则、排序统计规则、按日/按月汇总口径和查寝状态还原规则；查寝点名另做了主菜单界面联调。

## 仓库结构

```text
D-A-M-system/
├── M1/                              # M1 设计阶段文档
│   ├── 场景定义书.txt
│   ├── 数据文件格式说明.md
│   ├── 功能模块图.html
│   └── 数据查询功能模块图.html
├── M2/
│   ├── src/
│   │   ├── main.cpp                  # 主程序入口
│   │   ├── MainMenu.h / .cpp         # 主菜单：查询、记录管理、保存、另存为、特色功能、排序与统计、查寝点名、退出
│   │   ├── RecordMenu.h / .cpp       # 登记、修改、删除、查看全部记录
│   │   ├── DataSearch.h / .cpp       # 多条件查询、结果排序查看、导出与按宿舍统计（带独立自测入口）
│   │   ├── Record.h                   # 单条进出记录（11 个字段）
│   │   ├── RecordList.h / .cpp        # 单链表及增删改查
│   │   ├── FileStorage.h / .cpp       # CSV 加载/保存与字段校验
│   │   └── storage.h                  # 存储模块统一入口
│   └── tests/
│       ├── storage_test.cpp         # 存储模块自测（64 项）
│       └── data/records_errors.csv  # E01～E08 错误样例
├── M3/
│   ├── README.md                    # M3 阶段说明
│   ├── src/
│   │   ├── Warning.h / .cpp         # 配对校验、晚归/未归预警、预警导出
│   │   ├── SortStats.h / .cpp       # 主链表排序、每日/寝室/学生统计、按日/月时长汇总与菜单
│   │   ├── DormCheck.h / .cpp       # 查寝点名数据层：指定时间点的在寝/外出/无记录快照
│   │   └── DormCheckMenu.h / .cpp   # 查寝点名前端：汇总、分类名单、分页、导出
│   ├── tests/
│   │   ├── feature_test.cpp         # 特色功能自测（27 项）
│   │   ├── sort_stats_test.cpp      # 排序与统计自测（64 项）
│   │   ├── stay_summary_test.cpp    # 在寝时长按日/月汇总自测（30 项）
│   │   └── dorm_check_test.cpp      # 查寝点名自测（34 项）
│   └── docs/
│       ├── 测试用例表-数据存储与特色功能.md
│       ├── 调试记录-数据存储与特色功能.md
│       ├── 设计报告-数据存储与特色功能.md
│       ├── 调试记录-数据查询.md
│       ├── 测试用例表-排序统计与主菜单.md
│       ├── 调试记录-排序统计与主菜单.md
│       ├── 设计报告-排序统计与主菜单.md
│       ├── 测试用例表-在寝时长汇总.md
│       ├── 调试记录-统计扩展与集成验收.md
│       ├── 接口说明-查寝点名.md
│       ├── 测试用例表-查寝点名前端.md
│       └── M3最终验收与交付说明.md
├── data/records.csv                 # 样例进出记录（1564 条）
├── 学生姓名表_600.txt               # 600 人样例名单（参考数据，暂不参与运行时加载）
├── 调试过程中遇到的问题.md           # 5 个调试问题的单独说明
├── 小组分工与贡献表.md              # 成员分工、贡献与提交统计
├── 王子硕开发日志.md
├── 吕晨扬开发日志.md
├── 李金金开发日志.md
├── 郭昊鑫开发日志.md
├── .gitignore
└── README.md
```

## 数据文件与格式

### 进出记录 `data/records.csv`

- 默认路径：`data/records.csv`，UTF-8 无 BOM，LF 换行；读取时兼容 UTF-8 BOM 和 CRLF。
- 第一行固定为表头，11 列的名称和顺序不可变：

```csv
记录编号,学号,姓名,性别,学院,寝室楼,寝室号,进出类型,时间,事由,值班人
```

- 每行一条记录，字段用英文逗号分隔；字段含逗号或双引号时用双引号包裹，字段内的双引号写作 `""`。
- 记录编号匹配 `R` + 至少 4 位数字，全局唯一；时间格式为 `YYYY-MM-DD HH:MM`；性别只能是 `男`/`女`，进出类型只能是 `进`/`出`；只有事由可以为空。
- 样例数据：`data/records.csv` 共 1564 条记录（进 772 条、出 792 条），时间范围为 2026-12-01 至 2026-12-13。
- `学生姓名表_600.txt` 是 600 人的样例名单（含床号等额外字段）；按《数据文件格式说明》当前版本，系统只维护进出记录一张表，该文件仅作参考，不被 `loadFromFile` 读取。

### 加载容错与 `errors.log`

加载时对每个数据行做字段数量和取值校验。错误行跳过，不影响其余行；错误行按物理行号写入程序当前工作目录的 `errors.log`（UTF-8 无 BOM，制表符分隔）：

```text
行号<TAB>错误码<TAB>错误描述<TAB>原始数据行
```

| 错误码 | 含义 |
| --- | --- |
| E01 | 字段数量不是 11，或引号无法正确切分 |
| E02 | 记录编号为空或格式非法 |
| E03 | 记录编号与已成功加载的记录重复 |
| E04 | 学号为空、长度不在 4～20 或含字母数字以外的字符 |
| E05 | 必填字段为空或字段超长 |
| E06 | 性别不是 `男` 或 `女` |
| E07 | 进出类型不是 `进` 或 `出` |
| E08 | 时间格式错误或日期时间不存在 |

完整规则见 [`M1/数据文件格式说明.md`](M1/数据文件格式说明.md)。

## 编译与运行

环境：Windows 10/11，g++（MinGW-w64），C++17；不依赖第三方库。

### 主程序

在仓库根目录执行：

```powershell
mkdir build
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src -DDAM_SEARCH_NO_MAIN M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M2/src/DataSearch.cpp M2/src/RecordMenu.cpp M2/src/MainMenu.cpp M2/src/main.cpp `
  M3/src/Warning.cpp M3/src/SortStats.cpp M3/src/DormCheck.cpp M3/src/DormCheckMenu.cpp `
  -o build/DAM.exe
.\build\DAM.exe
```

注意：上面的反引号续行是 PowerShell 写法；在 cmd 中去掉反引号并写成一行即可。

运行后先输入数据文件路径（直接回车使用 `data/records.csv`），然后按主菜单操作。`DataSearch.cpp` 自带独立的查询自测 `main`，编进主程序时用 `-DDAM_SEARCH_NO_MAIN` 屏蔽。

主菜单（顶部显示当前数据文件、记录数和保存状态）：

```text
========== 宿舍进出信息管理系统 ==========
数据文件：data/records.csv
记录数：1564 条    状态：无未保存修改
------------------------------------------
  1. 数据查询（多条件、在寝状态、排序、导出、统计）
  2. 记录管理（登记、修改、删除、查看全部）
  3. 保存
  4. 另存为
  5. 特色功能（配对校验、晚归/未归预警）
  6. 排序与统计（排序、进出人次、在寝时长）
  7. 查寝点名（按时间查看在寝情况）
  0. 退出（有修改时自动保存）
```

### 存储模块自测

> 以下五个自测命令都在仓库根目录执行；如果 `build` 目录还没建，先执行 `mkdir build`（主程序编译命令中已经包含这一步）。

```powershell
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src M2/src/RecordList.cpp M2/src/FileStorage.cpp M2/tests/storage_test.cpp `
  -o build/storage_test.exe
.\build\storage_test.exe
```

预期最后一行输出：

```text
通过 64 项，失败 0 项
```

测试覆盖：主样例 `data/records.csv` 加载 1564 行、保存后回读内容一致、带 BOM 文件、空文件/只有表头的文件、错误样例（成功 12 行/跳过 12 行，E01～E08 全部出现）、`errors.log`、链表增删改查、含引号字段保存回读、保存失败路径、CSV 引号边界、CRLF、空行行号、中文和空格路径等。

自测程序需要在仓库根目录运行（它会读取 `data/records.csv` 和 `M2/tests/data/records_errors.csv`），并在当前目录写 `build/` 下的临时文件和 `errors.log`。`build/` 与 `*.log` 已被 `.gitignore` 忽略。

### 特色功能自测

```powershell
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/Warning.cpp M3/tests/feature_test.cpp -o build/feature_test.exe
.\build\feature_test.exe
```

预期最后一行输出：

```text
通过 27 项，失败 0 项
```

用例覆盖登记前的配对检查、全表配对异常、晚归/未归边界（22:30、次日 06:00）、预警导出（UTF-8 BOM），以及用样例数据核对：晚归 89 条、疑似未归 12 条、配对异常 34 处（涉及 25 人）。详细用例和界面联调记录见 [`M3/docs/测试用例表-数据存储与特色功能.md`](M3/docs/测试用例表-数据存储与特色功能.md)。

### 排序与统计自测

```powershell
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/Warning.cpp M3/src/SortStats.cpp M3/tests/sort_stats_test.cpp -o build/sort_stats_test.exe
.\build\sort_stats_test.exe
```

预期最后一行输出：

```text
通过 64 项，失败 0 项
```

覆盖主链表按时间、学号、寝室号排序，升序/降序、空表与单节点、排序稳定性与尾指针维护，以及每日进出统计、某寝室某日统计、学生配对与在寝时长、晚归/未归人数统计。详细用例见 [`M3/docs/测试用例表-排序统计与主菜单.md`](M3/docs/测试用例表-排序统计与主菜单.md)。

### 在寝时长按日/月汇总自测

```powershell
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/Warning.cpp M3/src/SortStats.cpp M3/tests/stay_summary_test.cpp `
  -o build/stay_summary_test.exe
.\build\stay_summary_test.exe
```

预期最后一行输出：

```text
通过 30 项，失败 0 项
```

覆盖同一进楼日多段配对累加、跨天/跨月/跨年配对按进楼日期或月份归属、无有效配对时输出为空，以及样例数据核对：250070 在 2026-12-01 为 376 分钟、240124 在 2026-12-03 为 917 分钟、240001 在 2026-12-06 为 277 分钟；全表 600 名学生的按日/按月汇总之和均等于各自总时长，全表合计 197432 分钟、464 对。详细用例见 [`M3/docs/测试用例表-在寝时长汇总.md`](M3/docs/测试用例表-在寝时长汇总.md)。

### 查寝点名自测

```powershell
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
  -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
  M3/src/DormCheck.cpp M3/tests/dorm_check_test.cpp -o build/dorm_check_test.exe
.\build\dorm_check_test.exe
```

预期最后一行输出：

```text
通过 34 项，失败 0 项
```

覆盖时间格式与闰年、23:00 整点边界、无记录学生、非法时间、空链表、汇总、排序、导出 CSV 格式，以及样例数据 12-06 和 12-13 两组查寝结果。前端菜单第 7 项的界面联调、分页、导出、EOF 和回归测试见 [`M3/docs/测试用例表-查寝点名前端.md`](M3/docs/测试用例表-查寝点名前端.md)。

> 本仓库代码目前不使用 C++17 专有特性，旧版 MinGW（如 Dev-C++ 自带 g++ 4.9.2）也可以用 `-std=c++11` 编译同一份源码；本机已验证主程序、存储自测、特色功能自测、排序统计自测、在寝时长汇总自测和查寝点名自测均可按 `-std=c++11` 编译通过。正式构建仍建议按项目约定使用 `-std=c++17`。

## 存储模块对外接口

其他模块只需包含 `M2/src/storage.h`。主要接口：

```cpp
bool loadFromFile(const std::string& path, RecordList& list, int& okRows, int& badRows);
bool validateRecord(const Record& rec, std::string& message);
bool saveToFile(const std::string& path, const RecordList& list);
bool addRecord(RecordList& list, const Record& rec);
bool removeRecord(RecordList& list, const std::string& recordId);
Record* findRecord(RecordList& list, const std::string& recordId);
void clearList(RecordList& list);
```

- `loadFromFile`：先清空 `list` 再按文件行序尾插建表；返回 `false` 时 `list` 为空、`okRows`/`badRows` 为 0（文件不存在或表头错误）。成功时通过 `okRows`、`badRows` 返回成功/跳过的行数，错误行写入当前目录的 `errors.log`。
- `validateRecord`：校验手工录入或修改后的记录字段，不检查编号是否重复；不合法时返回 `false`，`message` 为“错误码 + 原因”，供登记/修改菜单直接显示。
- `saveToFile`：按链表当前顺序写表头和数据行，UTF-8 无 BOM、LF 换行；先写 `<path>.tmp` 再替换目标文件，失败时保留原文件并返回 `false`。
- `addRecord`：尾部插入；`recordId` 为空时自动生成下一条编号（当前最大编号 + 1），指定编号时要求格式合法且不重复。
- `removeRecord`：按记录编号删除节点，保持链表不断链。
- `modifyRecord`：按记录编号修改内容，编号本身不允许修改；`findRecordNode` 返回节点指针；`nextRecordId` 计算下一条编号。
- `RecordList` 禁止拷贝，避免两个链表指向同一批节点重复释放。

完整声明见 [`M2/src/RecordList.h`](M2/src/RecordList.h)、[`M2/src/FileStorage.h`](M2/src/FileStorage.h)、[`M2/src/Record.h`](M2/src/Record.h) 和 [`M2/src/storage.h`](M2/src/storage.h)。

特色功能接口在 [`M3/src/Warning.h`](M3/src/Warning.h)：`findPairingIssues`、`checkPairingBeforeRegister`、`findWarningList`、`exportWarningList`、`featureMenu`。

排序接口在 [`M2/src/RecordList.h`](M2/src/RecordList.h)：`SortField` 取 `SORT_BY_TIME`、`SORT_BY_STUDENT_ID`、`SORT_BY_ROOM`，调用 `sortRecords(RecordList&, SortField, bool descending = false)`，只调整主链表节点顺序并保持 `head`、`tail`、`count` 一致；排序统计菜单排序后会把 `modified` 置为 `true`。

排序与统计接口在 [`M3/src/SortStats.h`](M3/src/SortStats.h)：`isValidDateText`、`getDailyStat`、`getDormDailyStat`、`getStudentStayStat`、`summarizeStayByDay`、`summarizeStayByMonth`、`formatStayDuration`、`sortStatsMenu`，结构体包括 `DailyStat`、`DormDailyStat`、`StudentStayStat`、`StayPair` 和 `StayPeriodTotal`。`summarizeStayByDay` / `summarizeStayByMonth` 把 `StudentStayStat::pairs` 按进楼日期/月份汇总为 `StayPeriodTotal`（`period`、`pairCount`、`minutes`），跨天或跨月的配对整段计入进楼当天/当月；子菜单第 7 项在总时长之后同时显示这两张汇总表。

查寝点名数据接口在 [`M3/src/DormCheck.h`](M3/src/DormCheck.h)：`isValidCheckTime`、`runDormCheck`、`summarizeDormCheck`、`exportDormCheck`，结构体为 `DormCheckEntry` 和 `DormCheckSummary`。前端入口在 [`M3/src/DormCheckMenu.h`](M3/src/DormCheckMenu.h) 的 `dormCheckMenu(const RecordList&)`，对应主菜单第 7 项；具体口径和导出格式见 [`M3/docs/接口说明-查寝点名.md`](M3/docs/接口说明-查寝点名.md)。

## 编码约定

- 所有 `.cpp`、`.h` 和 Markdown 文档使用 UTF-8 无 BOM，不要提交乱码或 GBK 文件。
- 源码编译时统一加 `-finput-charset=UTF-8 -fexec-charset=UTF-8`；Windows 控制台测试程序启动时设置代码页为 65001（UTF-8），确保中文正常显示。
- 程序从控制台读取的数据文件路径按 UTF-8 处理；Windows 下 `FileStorage` 会转成 UTF-16 路径调用 `_wfopen`/`MoveFileExW`，支持中文文件名和带空格的路径。
- 数据文件保存为 UTF-8 无 BOM、LF 换行；加载时兼容 UTF-8 BOM 与 CRLF。
- CSV 的字段顺序、字段名和错误码规则以《数据文件格式说明》v1.0 为准；修改格式时需同步更新格式说明和样例数据。

## 设计文档

- 《场景定义书》v1.0：[`M1/场景定义书.txt`](M1/场景定义书.txt)
- 《数据文件格式说明》v1.0：[`M1/数据文件格式说明.md`](M1/数据文件格式说明.md)
- 功能模块图：[`M1/功能模块图.html`](M1/功能模块图.html)（浏览器打开）
- 数据查询功能模块图：[`M1/数据查询功能模块图.html`](M1/数据查询功能模块图.html)（浏览器打开）
- M3 测试用例表（数据存储与特色功能）：[`M3/docs/测试用例表-数据存储与特色功能.md`](M3/docs/测试用例表-数据存储与特色功能.md)
- M3 调试记录（数据存储与特色功能）：[`M3/docs/调试记录-数据存储与特色功能.md`](M3/docs/调试记录-数据存储与特色功能.md)
- M3 设计报告（数据存储与特色功能）：[`M3/docs/设计报告-数据存储与特色功能.md`](M3/docs/设计报告-数据存储与特色功能.md)
- M3 调试记录（数据查询）：[`M3/docs/调试记录-数据查询.md`](M3/docs/调试记录-数据查询.md)
- M3 测试用例表（排序统计与主菜单）：[`M3/docs/测试用例表-排序统计与主菜单.md`](M3/docs/测试用例表-排序统计与主菜单.md)
- M3 调试记录（排序统计与主菜单）：[`M3/docs/调试记录-排序统计与主菜单.md`](M3/docs/调试记录-排序统计与主菜单.md)
- M3 设计报告（排序统计与主菜单）：[`M3/docs/设计报告-排序统计与主菜单.md`](M3/docs/设计报告-排序统计与主菜单.md)
- M3 测试用例表（在寝时长汇总）：[`M3/docs/测试用例表-在寝时长汇总.md`](M3/docs/测试用例表-在寝时长汇总.md)
- M3 调试记录（统计扩展与集成验收）：[`M3/docs/调试记录-统计扩展与集成验收.md`](M3/docs/调试记录-统计扩展与集成验收.md)
- M3 接口说明（查寝点名，前端实现与接口）：[`M3/docs/接口说明-查寝点名.md`](M3/docs/接口说明-查寝点名.md)
- M3 测试用例表（查寝点名前端）：[`M3/docs/测试用例表-查寝点名前端.md`](M3/docs/测试用例表-查寝点名前端.md)
- M3 最终验收与交付说明：[`M3/docs/M3最终验收与交付说明.md`](M3/docs/M3最终验收与交付说明.md)

## 团队分工

| 成员 | 主要分工 | 开发日志 |
| --- | --- | --- |
| 王子硕 | 场景定义书、样例数据、单链表与存储模块、M3 特色功能（配对校验、晚归/未归预警）、查寝点名后端与数据存储测试 | [`王子硕开发日志.md`](王子硕开发日志.md) |
| 吕晨扬 | 数据文件格式说明、主程序入口与主菜单、记录管理菜单、M3 排序与统计菜单、查寝点名前端接入、相关测试与文档 | [`吕晨扬开发日志.md`](吕晨扬开发日志.md) |
| 李金金 | 功能模块图、M2 数据输入输出（加载/保存/中文路径）、集成自测与 README、M3 统计扩展（在寝时长按日/月汇总）、最终验收与交付说明 | [`李金金开发日志.md`](李金金开发日志.md) |
| 郭昊鑫 | 数据查询模块（多条件查询、统计、导出）与查询功能设计 | [`郭昊鑫开发日志.md`](郭昊鑫开发日志.md) |

个人分工和阶段进展以各自开发日志为准，更完整的贡献与提交统计见 [`小组分工与贡献表.md`](小组分工与贡献表.md)。

## 已知待办与说明

1. 阶段标签：已补打 M1-设计阶段、M2-基础实现、M3-完整实现 三个里程碑标签，M1 原有的四个分项标签保留；详见仓库 Tags。
2. 《数据查询功能模块图》已按当前单文件 11 列 CSV 和 `RecordList` 口径同步修订，旧版 `students.txt` / `records.txt` 说明仅作为历史设计记录保留在各自开发日志中。
3. 查寝点名已接入主菜单第 7 项（`M3/src/DormCheckMenu.*`），无独立学生表、“无记录”不等同于当时不在校等限制见 [`M3/docs/接口说明-查寝点名.md`](M3/docs/接口说明-查寝点名.md)。
