// 在寝时长按进楼日期/月份汇总自测（M3 第二次交付，李金金）
// 覆盖：同一日多段配对累加、跨天/跨年配对归属、空配对、样例学生及全表汇总不变量。
//
// 编译（仓库根目录）：
//   g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
//     -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
//     M3/src/Warning.cpp M3/src/SortStats.cpp M3/tests/stay_summary_test.cpp `
//     -o build/stay_summary_test.exe
// 运行：build\stay_summary_test.exe
// 本机 g++ 4.9.2 实际用 -std=c++11 编译同一份源码。

#include "SortStats.h"

#include <iostream>
#include <set>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

int gPass = 0;
int gFail = 0;

void check(const std::string& name, bool ok) {
    if (ok) {
        ++gPass;
        std::cout << "[PASS] " << name << '\n';
    } else {
        ++gFail;
        std::cout << "[FAIL] " << name << '\n';
    }
}

StayPair makePair(const std::string& inTime, const std::string& outTime, long long minutes) {
    StayPair p;
    p.inTime = inTime;
    p.outTime = outTime;
    p.minutes = minutes;
    return p;
}

long long sumMinutes(const std::vector<StayPeriodTotal>& items) {
    long long total = 0;
    for (std::size_t i = 0; i < items.size(); ++i) {
        total += items[i].minutes;
    }
    return total;
}

int sumPairs(const std::vector<StayPeriodTotal>& items) {
    int total = 0;
    for (std::size_t i = 0; i < items.size(); ++i) {
        total += items[i].pairCount;
    }
    return total;
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    // ==================== 1. 构造配对：按日/按月归属 ====================
    // pairs 故意不按时间顺序放入，汇总结果仍须按日期/月份升序。
    StudentStayStat stat;
    stat.pairs.push_back(
        makePair("2026-12-31 23:00", "2027-01-01 07:00", 480));   // 跨年、跨月
    stat.pairs.push_back(
        makePair("2026-12-01 08:00", "2026-12-01 12:30", 270));   // 普通当日
    stat.pairs.push_back(
        makePair("2026-12-02 23:00", "2026-12-03 01:00", 120));   // 跨天
    stat.pairs.push_back(
        makePair("2026-12-02 21:00", "2026-12-03 07:00", 600));   // 同一进楼日第二段、跨天
    stat.pairs.push_back(
        makePair("2027-01-01 08:00", "2027-01-01 09:15", 75));    // 新月份
    stat.pairCount = 5;
    stat.totalMinutes = 1545;

    std::vector<StayPeriodTotal> days;
    summarizeStayByDay(stat, days);
    check("按日汇总共 4 个有配对的进楼日期", days.size() == 4);
    check("2026-12-01：1 对、270 分钟",
          days.size() == 4 && days[0].period == "2026-12-01" &&
              days[0].pairCount == 1 && days[0].minutes == 270);
    check("2026-12-02 两段同进楼日配对累加：2 对、720 分钟",
          days.size() == 4 && days[1].period == "2026-12-02" &&
              days[1].pairCount == 2 && days[1].minutes == 720);
    check("跨年配对 2026-12-31 23:00→2027-01-01 07:00 整段计入进楼日 2026-12-31",
          days.size() == 4 && days[2].period == "2026-12-31" &&
              days[2].pairCount == 1 && days[2].minutes == 480);
    check("2027-01-01 只计当天进的 75 分钟，不把跨年出楼时间另算一天",
          days.size() == 4 && days[3].period == "2027-01-01" &&
              days[3].pairCount == 1 && days[3].minutes == 75);
    check("按时段汇总的分钟数与配对数不丢不重", sumMinutes(days) == 1545 && sumPairs(days) == 5);

    std::vector<StayPeriodTotal> months;
    summarizeStayByMonth(stat, months);
    check("按月汇总共 2 个月份", months.size() == 2);
    check("2026-12：4 对、1470 分钟（含 2026-12-31 进的跨月配对）",
          months.size() == 2 && months[0].period == "2026-12" &&
              months[0].pairCount == 4 && months[0].minutes == 1470);
    check("2027-01：1 对、75 分钟",
          months.size() == 2 && months[1].period == "2027-01" &&
              months[1].pairCount == 1 && months[1].minutes == 75);
    check("按月汇总的分钟数与配对数不丢不重",
          sumMinutes(months) == 1545 && sumPairs(months) == 5);

    std::vector<StayPeriodTotal> emptyDays(1);
    std::vector<StayPeriodTotal> emptyMonths(1);
    summarizeStayByDay(StudentStayStat(), emptyDays);
    summarizeStayByMonth(StudentStayStat(), emptyMonths);
    check("没有有效配对时按日汇总为空", emptyDays.empty());
    check("没有有效配对时按月汇总为空", emptyMonths.empty());

    // ==================== 2. 样例数据：与 getStudentStayStat 配对结果一致 ====================
    RecordList records;
    int okRows = 0;
    int badRows = 0;
    bool loaded = loadFromFile("data/records.csv", records, okRows, badRows);
    check("加载样例数据 1564 条", loaded && okRows == 1564 && badRows == 0 &&
                                      records.count == 1564);

    StudentStayStat student;
    check("样例学生 250070 统计成功",
          getStudentStayStat(records, "250070", student) && student.pairCount == 1 &&
              student.totalMinutes == 376);
    summarizeStayByDay(student, days);
    summarizeStayByMonth(student, months);
    check("250070 按日：2026-12-01 1 对、6 小时 16 分钟（376 分钟）",
          days.size() == 1 && days[0].period == "2026-12-01" &&
              days[0].pairCount == 1 && days[0].minutes == 376 &&
              formatStayDuration(days[0].minutes) == "6 小时 16 分钟");
    check("250070 按月：2026-12 1 对、376 分钟",
          months.size() == 1 && months[0].period == "2026-12" &&
              months[0].pairCount == 1 && months[0].minutes == 376);

    check("样例学生 240124 统计成功",
          getStudentStayStat(records, "240124", student) && student.pairCount == 1 &&
              student.totalMinutes == 917);
    summarizeStayByDay(student, days);
    summarizeStayByMonth(student, months);
    check("240124 按日：2026-12-03 1 对、917 分钟",
          days.size() == 1 && days[0].period == "2026-12-03" &&
              days[0].pairCount == 1 && days[0].minutes == 917);
    check("240124 按月：2026-12 1 对、917 分钟",
          months.size() == 1 && months[0].period == "2026-12" &&
              months[0].pairCount == 1 && months[0].minutes == 917);

    check("样例学生 240001（3 进 1 出）只保留 13:40→18:17 的一对 277 分钟",
          getStudentStayStat(records, "240001", student) && student.pairCount == 1 &&
              student.totalMinutes == 277);
    summarizeStayByDay(student, days);
    summarizeStayByMonth(student, months);
    check("240001 按日：2026-12-06 1 对、277 分钟",
          days.size() == 1 && days[0].period == "2026-12-06" &&
              days[0].pairCount == 1 && days[0].minutes == 277);
    check("240001 按月：2026-12 1 对、277 分钟",
          months.size() == 1 && months[0].period == "2026-12" &&
              months[0].pairCount == 1 && months[0].minutes == 277);

    check("样例学生 260195（进、进，无有效配对）仍能查到记录",
          getStudentStayStat(records, "260195", student) && student.inCount == 2 &&
              student.outCount == 0 && student.pairCount == 0);
    summarizeStayByDay(student, days);
    summarizeStayByMonth(student, months);
    check("无有效配对的学生按日汇总为空", days.empty());
    check("无有效配对的学生按月汇总为空", months.empty());

    // ==================== 3. 全表不变量：每个学生的日/月汇总之和 = 总时长 ====================
    std::set<std::string> studentIds;
    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        studentIds.insert(cur->data.studentId);
    }
    int checkedStudents = 0;
    int allMatch = 0;
    long long dayTotal = 0;
    long long monthTotal = 0;
    int dayPairs = 0;
    int monthPairs = 0;
    for (std::set<std::string>::const_iterator it = studentIds.begin();
         it != studentIds.end(); ++it) {
        if (!getStudentStayStat(records, *it, student)) {
            continue;
        }
        ++checkedStudents;
        summarizeStayByDay(student, days);
        summarizeStayByMonth(student, months);
        const bool same = sumMinutes(days) == student.totalMinutes &&
                          sumMinutes(months) == student.totalMinutes &&
                          sumPairs(days) == student.pairCount &&
                          sumPairs(months) == student.pairCount;
        if (same) {
            ++allMatch;
        }
        dayTotal += sumMinutes(days);
        monthTotal += sumMinutes(months);
        dayPairs += sumPairs(days);
        monthPairs += sumPairs(months);
    }
    check("样例数据共 600 名学生", studentIds.size() == 600);
    check("600 名学生全部统计成功", checkedStudents == 600);
    check("每名学生的按日/按月汇总都等于 totalMinutes 和 pairCount", allMatch == 600);
    check("全表按日汇总：197432 分钟、464 对", dayTotal == 197432 && dayPairs == 464);
    check("全表按月汇总：197432 分钟、464 对", monthTotal == 197432 && monthPairs == 464);

    std::cout << "\n通过 " << gPass << " 项，失败 " << gFail << " 项\n";
    return gFail == 0 ? 0 : 1;
}
