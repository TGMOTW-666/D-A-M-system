// 统计分析自测（M3，李金金负责部分）：每日进出人次、某寝室某日进出人次、
// 某学生进出次数与在寝时长（含跨天/跨月、异常配对、乱序插入）
//
// 编译（仓库根目录）：
//   g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
//     -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
//     M3/src/Statistics.cpp M3/tests/statistics_test.cpp -o build/statistics_test.exe
// 运行：build\statistics_test.exe（在仓库根目录运行，读取 data/records.csv）
// 本机 g++ 4.9.2 实际用 -std=c++11 编译同一份源码。

#include "Statistics.h"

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

Record makeRec(const std::string& id, const std::string& sid, const std::string& name,
               const std::string& type, const std::string& time,
               const std::string& room = "101") {
    Record r;
    r.recordId = id;
    r.studentId = sid;
    r.name = name;
    r.gender = "男";
    r.college = "计算机学院";
    r.building = "7栋";
    r.room = room;
    r.type = type;
    r.time = time;
    r.reason = "";
    r.dutyPerson = "王慧";
    return r;
}

const DailyCount* findDay(const std::vector<DailyCount>& days, const std::string& date) {
    for (std::size_t i = 0; i < days.size(); ++i) {
        if (days[i].date == date) {
            return &days[i];
        }
    }
    return NULL;
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    // ==================== 1. 构造数据：每日进出人次 ====================
    RecordList list;
    addRecord(list, makeRec("R0001", "240001", "张三", "进", "2026-12-01 08:00"));
    addRecord(list, makeRec("R0002", "240001", "张三", "出", "2026-12-01 12:30"));
    addRecord(list, makeRec("R0003", "240001", "张三", "进", "2026-12-02 21:00"));
    addRecord(list, makeRec("R0004", "240001", "张三", "出", "2026-12-03 07:00"));
    addRecord(list, makeRec("R0005", "240002", "李四", "进", "2026-12-01 09:00", "102"));
    addRecord(list, makeRec("R0006", "240002", "李四", "出", "2026-12-01 10:00", "102"));
    addRecord(list, makeRec("R0007", "240002", "李四", "出", "2026-12-01 11:00", "102"));
    addRecord(list, makeRec("R0008", "240003", "王五", "出", "2026-12-01 07:00", "102"));
    addRecord(list, makeRec("R0009", "240003", "王五", "进", "2026-12-01 08:00", "102"));
    addRecord(list, makeRec("R0010", "240003", "王五", "进", "2026-12-01 09:00", "102"));
    addRecord(list, makeRec("R0011", "240003", "王五", "出", "2026-12-01 12:00", "102"));
    addRecord(list, makeRec("R0012", "240004", "赵六", "进", "2026-12-31 23:00"));
    addRecord(list, makeRec("R0013", "240004", "赵六", "出", "2027-01-01 07:00"));

    check("构造数据 13 条记录", list.count == 13);

    std::vector<DailyCount> days;
    countDaily(list, days);
    check("每日统计共 5 个有记录的日期", days.size() == 5);
    check("日期按升序排列",
          days.size() == 5 && days.front().date == "2026-12-01" &&
              days.back().date == "2027-01-01");

    const DailyCount* d = findDay(days, "2026-12-01");
    check("2026-12-01 进 4、出 5、合计 9", d != NULL && d->inCount == 4 && d->outCount == 5 &&
                                                d->totalCount() == 9);
    d = findDay(days, "2026-12-02");
    check("2026-12-02 进 1、出 0、合计 1",
          d != NULL && d->inCount == 1 && d->outCount == 0 && d->totalCount() == 1);
    d = findDay(days, "2026-12-03");
    check("2026-12-03 进 0、出 1、合计 1",
          d != NULL && d->inCount == 0 && d->outCount == 1 && d->totalCount() == 1);
    d = findDay(days, "2026-12-31");
    check("2026-12-31 进 1、出 0", d != NULL && d->inCount == 1 && d->outCount == 0);
    d = findDay(days, "2027-01-01");
    check("2027-01-01 跨年后仍按日期统计（出 1）",
          d != NULL && d->inCount == 0 && d->outCount == 1);

    int sumIn = 0;
    int sumOut = 0;
    for (std::size_t i = 0; i < days.size(); ++i) {
        sumIn += days[i].inCount;
        sumOut += days[i].outCount;
    }
    check("每日合计与原始记录一致（进 6、出 7、共 13）",
          sumIn == 6 && sumOut == 7 && sumIn + sumOut == 13);

    RecordList empty;
    std::vector<DailyCount> emptyDays;
    countDaily(empty, emptyDays);
    check("空链表每日统计为空", emptyDays.empty());

    // ==================== 2. 构造数据：某寝室某日进出人次 ====================
    DormDailyCount dorm;
    bool ok = countDormOnDate(list, "7栋", "101", "2026-12-01", dorm);
    check("7栋 101 在 2026-12-01：进 1、出 1、合计 2",
          ok && dorm.inCount == 1 && dorm.outCount == 1 && dorm.totalCount() == 2);
    check("寝室某日结果回填楼栋、寝室号、日期",
          dorm.building == "7栋" && dorm.room == "101" && dorm.date == "2026-12-01");

    ok = countDormOnDate(list, "", "102", "2026-12-01", dorm);
    check("只输寝室号 102：不限楼栋，进 3、出 4、合计 7",
          ok && dorm.inCount == 3 && dorm.outCount == 4 && dorm.totalCount() == 7);

    ok = countDormOnDate(list, "7栋", "", "2026-12-01", dorm);
    check("只输楼栋 7栋：整栋，进 4、出 5、合计 9",
          ok && dorm.inCount == 4 && dorm.outCount == 5 && dorm.totalCount() == 9);

    ok = countDormOnDate(list, "7栋", "101", "2026-12-31", dorm);
    check("跨年当日 2026-12-31 7栋 101：进 1、出 0",
          ok && dorm.inCount == 1 && dorm.outCount == 0 && dorm.totalCount() == 1);

    ok = countDormOnDate(list, "7栋", "101", "2026-12-04", dorm);
    check("合法日期但无记录：返回 true 且计数为 0",
          ok && dorm.totalCount() == 0 && dorm.date == "2026-12-04");

    ok = countDormOnDate(list, "7栋", "101", "2026-02-30", dorm);
    check("不存在的日期 2026-02-30 返回 false", !ok && dorm.totalCount() == 0);
    ok = countDormOnDate(list, "7栋", "101", "2026-12-1", dorm);
    check("日期格式不合法 2026-12-1 返回 false", !ok);

    ok = countDormOnDate(empty, "7栋", "101", "2026-12-01", dorm);
    check("空链表某寝室某日返回 true 且计数为 0", ok && dorm.totalCount() == 0);

    // ==================== 3. 构造数据：学生在寝时长 ====================
    StudentStayStats stats;
    ok = countStudentStay(list, "240001", stats);
    check("240001 统计成功且基本信息正确",
          ok && stats.studentId == "240001" && stats.name == "张三" &&
              stats.building == "7栋" && stats.room == "101");
    check("240001 进 2 次、出 2 次、有效配对 2 对、在寝 870 分钟",
          ok && stats.inCount == 2 && stats.outCount == 2 && stats.pairedCount == 2 &&
              stats.totalMinutes == 870 && stats.unmatchedIn == 0 &&
              stats.unmatchedOut == 0);
    check("240001 两段配对：08:00→12:30 为 270 分钟，21:00→次日 07:00 为 600 分钟",
          stats.sessions.size() == 2 && stats.sessions[0].inRecordId == "R0001" &&
              stats.sessions[0].outRecordId == "R0002" && stats.sessions[0].minutes == 270 &&
              stats.sessions[1].inRecordId == "R0003" &&
              stats.sessions[1].outRecordId == "R0004" && stats.sessions[1].minutes == 600 &&
              stats.sessions[1].outTime == "2026-12-03 07:00");

    std::vector<DailyStay> daily;
    summarizeStayByDate(stats, daily);
    check("按日汇总 2 天：12-01 270 分钟、12-02 600 分钟（跨天配对计入进楼日）",
          daily.size() == 2 && daily[0].date == "2026-12-01" && daily[0].minutes == 270 &&
              daily[0].pairedCount == 1 && daily[1].date == "2026-12-02" &&
              daily[1].minutes == 600 && daily[1].pairedCount == 1);

    std::vector<MonthlyStay> monthly;
    summarizeStayByMonth(stats, monthly);
    check("按月汇总 2026-12：870 分钟、2 对",
          monthly.size() == 1 && monthly[0].month == "2026-12" &&
              monthly[0].minutes == 870 && monthly[0].pairedCount == 2);
    std::vector<DailyStay> noDaily;
    summarizeStayByDate(StudentStayStats(), noDaily);
    check("没有有效配对时按日汇总为空", noDaily.empty());

    ok = countStudentStay(list, "240002", stats);
    check("240002：进 1、出 2，配成 1 对 60 分钟，余 1 条出未配对（连续两次出）",
          ok && stats.inCount == 1 && stats.outCount == 2 && stats.pairedCount == 1 &&
              stats.totalMinutes == 60 && stats.unmatchedIn == 0 &&
              stats.unmatchedOut == 1);

    ok = countStudentStay(list, "240003", stats);
    check("240003：出、进、进、出 -> 只把相邻的后一个进与出配成 1 对 180 分钟",
          ok && stats.inCount == 2 && stats.outCount == 2 && stats.pairedCount == 1 &&
              stats.totalMinutes == 180 && stats.unmatchedIn == 1 &&
              stats.unmatchedOut == 1 && stats.sessions.size() == 1 &&
              stats.sessions[0].inRecordId == "R0010" &&
              stats.sessions[0].outRecordId == "R0011");

    ok = countStudentStay(list, "240004", stats);
    check("240004 跨年配对 2026-12-31 23:00 → 2027-01-01 07:00 = 480 分钟",
          ok && stats.pairedCount == 1 && stats.totalMinutes == 480 &&
              stats.unmatchedIn == 0 && stats.unmatchedOut == 0);
    summarizeStayByDate(stats, daily);
    summarizeStayByMonth(stats, monthly);
    check("跨年配对整段计入进楼日 2026-12-31 和进楼月 2026-12",
          daily.size() == 1 && daily[0].date == "2026-12-31" && daily[0].minutes == 480 &&
              monthly.size() == 1 && monthly[0].month == "2026-12" &&
              monthly[0].minutes == 480);

    // 结果先放脏数据，确认找不到学生时会被清零
    stats.totalMinutes = 999;
    stats.studentId = "old";
    ok = countStudentStay(list, "999999", stats);
    check("找不到学号时返回 false 且结果清零",
          !ok && stats.totalMinutes == 0 && stats.inCount == 0 && stats.studentId.empty());

    // 链表里时间乱序：出记录排在进记录前面，统计仍按时间排序后配对
    RecordList unsorted;
    addRecord(unsorted, makeRec("R0102", "240010", "甲", "出", "2026-12-05 18:00"));
    addRecord(unsorted, makeRec("R0101", "240010", "甲", "进", "2026-12-05 08:00"));
    ok = countStudentStay(unsorted, "240010", stats);
    check("记录在链表中乱序也能按时间配对：600 分钟、1 对",
          ok && stats.pairedCount == 1 && stats.totalMinutes == 600 &&
              stats.sessions.size() == 1 &&
              stats.sessions[0].inRecordId == "R0101" &&
              stats.sessions[0].outRecordId == "R0102");

    // ==================== 4. 用仓库样例数据核对 ====================
    RecordList records;
    int okRows = 0;
    int badRows = 0;
    bool loaded = loadFromFile("data/records.csv", records, okRows, badRows);
    check("加载样例数据 1564 条", loaded && okRows == 1564 && badRows == 0 &&
                                      records.count == 1564);

    countDaily(records, days);
    check("样例数据共 13 个有记录的日期", days.size() == 13);
    check("样例数据首日 2026-12-01：进 63、出 62、合计 125",
          !days.empty() && days[0].date == "2026-12-01" && days[0].inCount == 63 &&
              days[0].outCount == 62 && days[0].totalCount() == 125);
    check("样例数据末日 2026-12-13：进 52、出 56、合计 108",
          !days.empty() && days.back().date == "2026-12-13" && days.back().inCount == 52 &&
              days.back().outCount == 56 && days.back().totalCount() == 108);
    d = findDay(days, "2026-12-10");
    check("样例数据 2026-12-10：进 56、出 57、合计 113",
          d != NULL && d->inCount == 56 && d->outCount == 57 && d->totalCount() == 113);
    sumIn = 0;
    sumOut = 0;
    for (std::size_t i = 0; i < days.size(); ++i) {
        sumIn += days[i].inCount;
        sumOut += days[i].outCount;
    }
    check("样例数据每日合计：进 772、出 792、总 1564",
          sumIn == 772 && sumOut == 792 && sumIn + sumOut == 1564);

    ok = countDormOnDate(records, "7栋", "209", "2026-12-01", dorm);
    check("样例数据 7栋 209 在 2026-12-01：进 2、出 1、合计 3",
          ok && dorm.inCount == 2 && dorm.outCount == 1 && dorm.totalCount() == 3);

    ok = countStudentStay(records, "250070", stats);
    check("样例学生 250070 金坚强：进 2、出 1、1 对、在寝 376 分钟",
          ok && stats.name == "金坚强" && stats.inCount == 2 && stats.outCount == 1 &&
              stats.pairedCount == 1 && stats.totalMinutes == 376 &&
              stats.unmatchedIn == 1 && stats.unmatchedOut == 0);
    check("250070 唯一配对：R0001 07:02 进 → R0067 13:18 出",
          stats.sessions.size() == 1 && stats.sessions[0].inTime == "2026-12-01 07:02" &&
              stats.sessions[0].outTime == "2026-12-01 13:18" &&
              stats.sessions[0].inRecordId == "R0001" &&
              stats.sessions[0].outRecordId == "R0067");
    summarizeStayByDate(stats, daily);
    summarizeStayByMonth(stats, monthly);
    check("250070 按日/按月汇总均为 376 分钟",
          daily.size() == 1 && daily[0].date == "2026-12-01" && daily[0].minutes == 376 &&
              monthly.size() == 1 && monthly[0].month == "2026-12" &&
              monthly[0].minutes == 376);

    ok = countStudentStay(records, "240124", stats);
    check("样例学生 240124 李红玲：1 对、在寝 917 分钟",
          ok && stats.pairedCount == 1 && stats.totalMinutes == 917 &&
              stats.unmatchedIn == 0 && stats.unmatchedOut == 0);

    ok = countStudentStay(records, "240001", stats);
    check("样例学生 240001 郑彦敏（3 进 1 出）：只配对最后一个进，277 分钟、2 条进未配对",
          ok && stats.inCount == 3 && stats.outCount == 1 && stats.pairedCount == 1 &&
              stats.totalMinutes == 277 && stats.unmatchedIn == 2 &&
              stats.unmatchedOut == 0 && stats.sessions.size() == 1 &&
              stats.sessions[0].inTime == "2026-12-06 13:40" &&
              stats.sessions[0].outTime == "2026-12-06 18:17");

    // 全表汇总：按学号去重后逐个调用 countStudentStay
    std::set<std::string> studentIds;
    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        studentIds.insert(cur->data.studentId);
    }
    int allMinutes = 0;
    int allPairs = 0;
    int studentsWithPairs = 0;
    for (std::set<std::string>::const_iterator it = studentIds.begin();
         it != studentIds.end(); ++it) {
        if (countStudentStay(records, *it, stats) && stats.pairedCount > 0) {
            allMinutes += stats.totalMinutes;
            allPairs += stats.pairedCount;
            ++studentsWithPairs;
        }
    }
    check("样例数据共 600 名学生", studentIds.size() == 600);
    check("样例数据全表在寝时长 197432 分钟、464 对、432 人有有效配对",
          allMinutes == 197432 && allPairs == 464 && studentsWithPairs == 432);

    std::cout << "\n通过 " << gPass << " 项，失败 " << gFail << " 项\n";
    return gFail == 0 ? 0 : 1;
}
