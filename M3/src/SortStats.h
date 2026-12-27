#ifndef DAM_SORTSTATS_H
#define DAM_SORTSTATS_H

#include <string>
#include <vector>

#include "storage.h"

// 一次“进 → 出”的配对结果
struct StayPair {
    std::string inTime;
    std::string outTime;
    long long minutes;
};

// 某学生的进出统计；只统计按时间排序后相邻的“进 → 出”配对
struct StudentStayStat {
    std::string studentId;
    std::string name;
    std::string building;
    std::string room;
    int inCount;
    int outCount;
    int pairCount;
    long long totalMinutes;
    std::vector<StayPair> pairs;
};

// 某一天的进出人次
struct DailyStat {
    std::string date;
    int inCount;
    int outCount;
};

// 某寝室某一天的进出人次
struct DormDailyStat {
    std::string building;
    std::string room;
    std::string date;
    int inCount;
    int outCount;
};

// 日期必须是 YYYY-MM-DD，且为实际存在的日期
bool isValidDateText(const std::string& date);

// 以下统计函数扫描成功返回 true；没有匹配记录时计数为 0，仍返回 true。
// getStudentStayStat 在找不到该学生记录或学号为空时返回 false。
bool getDailyStat(const RecordList& records, const std::string& date, DailyStat& stat);
bool getDormDailyStat(const RecordList& records, const std::string& building,
                      const std::string& room, const std::string& date,
                      DormDailyStat& stat);
bool getStudentStayStat(const RecordList& records, const std::string& studentId,
                        StudentStayStat& stat);

// 把分钟数格式化为“X 小时 Y 分钟”，整小时显示为“X 小时”
std::string formatStayDuration(long long minutes);

// 排序与统计菜单。排序会修改链表顺序，并置 modified = true。
void sortStatsMenu(RecordList& records, bool& modified);

#endif // DAM_SORTSTATS_H
