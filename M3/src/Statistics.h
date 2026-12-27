#ifndef DAM_STATISTICS_H
#define DAM_STATISTICS_H

#include <string>
#include <vector>

#include "storage.h"

// 某一天的进出人次（按记录条数计：同一人当天的多条记录分别计入）
struct DailyCount {
    std::string date;   // YYYY-MM-DD
    int inCount;
    int outCount;
    DailyCount() : inCount(0), outCount(0) {}
    int totalCount() const { return inCount + outCount; }
};

// 某寝室某日的进出人次
struct DormDailyCount {
    std::string building;
    std::string room;
    std::string date;
    int inCount;
    int outCount;
    DormDailyCount() : inCount(0), outCount(0) {}
    int totalCount() const { return inCount + outCount; }
};

// 一对有效的“进—出”记录
struct StaySession {
    std::string inRecordId;
    std::string outRecordId;
    std::string inTime;
    std::string outTime;
    int minutes;
    StaySession() : minutes(0) {}
};

// 某名学生的进出次数与在寝时长
struct StudentStayStats {
    std::string studentId;
    std::string name;
    std::string building;
    std::string room;
    int inCount;       // “进”记录条数
    int outCount;      // “出”记录条数
    int pairedCount;   // 有效配对数，等于 sessions.size()
    int totalMinutes;  // 有效配对的在寝时长合计（分钟）
    int unmatchedIn;   // 未参与有效配对的“进”
    int unmatchedOut;  // 未参与有效配对的“出”
    std::vector<StaySession> sessions;
    StudentStayStats()
        : inCount(0), outCount(0), pairedCount(0), totalMinutes(0),
          unmatchedIn(0), unmatchedOut(0) {}
};

// 按日/按月汇总的在寝时长
struct DailyStay {
    std::string date;   // YYYY-MM-DD
    int minutes;
    int pairedCount;
    DailyStay() : minutes(0), pairedCount(0) {}
};

struct MonthlyStay {
    std::string month;  // YYYY-MM
    int minutes;
    int pairedCount;
    MonthlyStay() : minutes(0), pairedCount(0) {}
};

// 全表按日期统计进出人次：只输出有记录的日期，按日期升序。
void countDaily(const RecordList& records, std::vector<DailyCount>& days);

// 统计指定日期、指定寝室的进出人次。
// building 为空表示不限寝室楼，room 为空表示不限寝室号。
// date 不是合法的 YYYY-MM-DD（含 2 月 30 日这类不存在的日期）时返回 false，
// result 被清零；日期合法但当天该寝室没有记录时返回 true，计数为 0。
bool countDormOnDate(const RecordList& records, const std::string& building,
                     const std::string& room, const std::string& date,
                     DormDailyCount& result);

// 统计某学生的进出次数与在寝时长。
// 配对规则：把该生的记录按时间升序（同一时刻按记录编号）排列后，只有相邻的
// “进”紧跟“出”才算一对有效配对，时长 = 出时间 - 进时间（分钟）；连续同类、
// 开头没有对应“进”的“出”、结尾没有对应“出”的“进”都不计入时长，只分别记入
// unmatchedOut / unmatchedIn。找不到该生时返回 false，result 被清零。
bool countStudentStay(const RecordList& records, const std::string& studentId,
                      StudentStayStats& result);

// 把某学生的有效配对按“进楼日期”汇总为每日在寝时长，按日期升序。
// 跨天的配对整段计入进楼当天，不拆到午夜两侧；没有有效配对时输出为空。
void summarizeStayByDate(const StudentStayStats& stats, std::vector<DailyStay>& days);

// 把某学生的有效配对按“进楼月份”（YYYY-MM）汇总为每月在寝时长，按月份升序。
// 跨月的配对整段计入进楼当月。
void summarizeStayByMonth(const StudentStayStats& stats, std::vector<MonthlyStay>& months);

// 统计分析菜单（主菜单第 6 项）：每日进出人次、指定日期、某寝室某日、
// 某学生进出次数与在寝时长；选 0 返回上级菜单。
void statisticsMenu(const RecordList& records);

#endif // DAM_STATISTICS_H
