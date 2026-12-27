// ============================================================
//  D-A-M-system 统计分析模块（M3，李金金负责部分）
//
//  依据《场景定义书》4.5 统计分析，补上 M3 剩下的三项统计：
//    1. 某日进出总人次、进/出各多少（countDaily）
//    2. 某寝室某日的进出人次（countDormOnDate）
//    3. 某学生的进出次数与在寝时长（countStudentStay）
//
//  统计只读取 RecordList，不修改链表和记录，也不改变文件顺序。
//  在寝时长的配对口径：同一学生的记录按时间升序（同一时刻按记录编号）排列后，
//  相邻的“进”紧跟“出”才算一对有效配对；连续同类、开头落单的“出”、
//  结尾落单的“进”都不计入时长。
//
//  编译（仓库根目录）：
//    g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 `
//      -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp `
//      M3/src/Statistics.cpp M3/tests/statistics_test.cpp -o build/statistics_test.exe
//  本机 g++ 4.9.2 实际用 -std=c++11 编译同一份源码。
// ============================================================

#include "Statistics.h"

#include <algorithm>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

const int kInputEnd = -1;
const int kInputError = -2;
const int kPageSize = 10;

std::string trim(const std::string& s) {
    std::size_t begin = 0;
    while (begin < s.size() && (s[begin] == ' ' || s[begin] == '\t')) {
        ++begin;
    }
    std::size_t end = s.size();
    while (end > begin && (s[end - 1] == ' ' || s[end - 1] == '\t')) {
        --end;
    }
    return s.substr(begin, end - begin);
}

// 整行读取菜单编号：输入结束返回 kInputEnd，输入不合法返回 kInputError
int readChoice() {
    std::string line;
    if (!std::getline(std::cin, line)) {
        return kInputEnd;
    }
    std::istringstream in(line);
    int choice = 0;
    char extra = 0;
    if (!(in >> choice) || (in >> extra)) {
        std::cout << "输入有误，请输入数字。\n";
        return kInputError;
    }
    return choice;
}

bool pageBreak() {
    std::cout << "按回车继续，输入 q 结束查看：";
    std::string key;
    if (!std::getline(std::cin, key)) {
        std::cout << "\n";
        return false;
    }
    key = trim(key);
    return !(key == "q" || key == "Q");
}

// ==================== 日期与时间辅助 ====================

int toInt(const std::string& s, std::size_t pos, std::size_t len) {
    int value = 0;
    for (std::size_t i = 0; i < len; ++i) {
        value = value * 10 + (s[pos + i] - '0');
    }
    return value;
}

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}

// 解析并校验 yyyy-mm-dd（含闰年、每月天数）
bool parseDate(const std::string& d, int& year, int& month, int& day) {
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') {
        return false;
    }
    for (std::size_t i = 0; i < d.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (d[i] < '0' || d[i] > '9') {
            return false;
        }
    }
    year = toInt(d, 0, 4);
    month = toInt(d, 5, 2);
    day = toInt(d, 8, 2);
    if (month < 1 || month > 12) {
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        return false;
    }
    return true;
}

bool isValidDate(const std::string& d) {
    int year = 0;
    int month = 0;
    int day = 0;
    return parseDate(d, year, month, day);
}

// 解析 yyyy-mm-dd HH:MM
bool parseDateTime(const std::string& s, int& year, int& month, int& day,
                   int& hour, int& minute) {
    if (s.size() != 16 || s[10] != ' ' || s[13] != ':') {
        return false;
    }
    if (!parseDate(s.substr(0, 10), year, month, day)) {
        return false;
    }
    for (std::size_t i = 11; i < 16; ++i) {
        if (i == 13) {
            continue;
        }
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
    }
    hour = toInt(s, 11, 2);
    minute = toInt(s, 14, 2);
    return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

// 公历日期距 1970-01-01 的天数（Howard Hinnant 的 days_from_civil 算法）
long long daysFromCivil(int y, int m, int d) {
    y -= (m <= 2) ? 1 : 0;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const int yoe = y - era * 400;
    const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return static_cast<long long>(era) * 146097 + doe - 719468;
}

// 把 yyyy-mm-dd HH:MM 换成绝对分钟数；格式非法返回 -1
long long absoluteMinutes(const std::string& time) {
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    if (!parseDateTime(time, year, month, day, hour, minute)) {
        return -1;
    }
    return daysFromCivil(year, month, day) * 1440 + hour * 60 + minute;
}

std::string formatDuration(int minutes) {
    std::ostringstream out;
    if (minutes < 60) {
        out << minutes << " 分钟";
    } else {
        out << (minutes / 60) << " 小时 " << (minutes % 60) << " 分钟";
    }
    return out.str();
}

// 合计处同时给出“x 小时 y 分钟（n 分钟）”，不足 1 小时只显示分钟
std::string formatDurationDetail(int minutes) {
    if (minutes < 60) {
        return formatDuration(minutes);
    }
    std::ostringstream out;
    out << formatDuration(minutes) << "（" << minutes << " 分钟）";
    return out.str();
}

// 把宿舍输入拆成寝室楼和寝室号（"栋"在 UTF-8 里占 3 个字节）：
//   "7栋 209" / "7栋209" -> building = "7栋", room = "209"
//   "209"                -> building = ""（不限楼栋）, room = "209"
//   "7栋"                -> building = "7栋", room = ""（整栋）
void splitDormInput(const std::string& input, std::string& building, std::string& room) {
    building.clear();
    room.clear();
    const std::string unit = "栋";
    std::size_t pos = input.find(unit);
    if (pos != std::string::npos) {
        building = input.substr(0, pos + unit.size());
        room = trim(input.substr(pos + unit.size()));
    } else {
        room = input;
    }
}

// ==================== 菜单流程 ====================

void showDailyCounts(const RecordList& records) {
    std::vector<DailyCount> days;
    countDaily(records, days);
    if (days.empty()) {
        std::cout << "当前没有进出记录，无法统计。\n";
        return;
    }

    std::cout << "\n---------- 每日进出人次 ----------\n";
    std::cout << "日期 | 进（人次） | 出（人次） | 合计（人次）\n";
    int totalIn = 0;
    int totalOut = 0;
    for (std::size_t i = 0; i < days.size(); ++i) {
        const DailyCount& d = days[i];
        std::cout << d.date << " | " << d.inCount << " | " << d.outCount << " | "
                  << d.totalCount() << "\n";
        totalIn += d.inCount;
        totalOut += d.outCount;
        if ((i + 1) % kPageSize == 0 && i + 1 < days.size()) {
            if (!pageBreak()) {
                return;
            }
        }
    }
    std::cout << "共 " << days.size() << " 天：进 " << totalIn << " 人次，出 " << totalOut
              << " 人次，合计 " << (totalIn + totalOut) << " 人次。\n";
}

void showDailyCountForDate(const RecordList& records) {
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法统计。\n";
        return;
    }

    std::cout << "请输入日期（yyyy-mm-dd，输入 0 返回）：";
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\n";
        return;
    }
    line = trim(line);
    if (line.empty() || line == "0") {
        return;
    }
    if (!isValidDate(line)) {
        std::cout << "日期格式不正确，应为 yyyy-mm-dd（例如 2026-12-01）。\n";
        return;
    }

    std::vector<DailyCount> days;
    countDaily(records, days);
    for (std::size_t i = 0; i < days.size(); ++i) {
        if (days[i].date == line) {
            std::cout << line << "：进 " << days[i].inCount << " 人次，出 " << days[i].outCount
                      << " 人次，合计 " << days[i].totalCount() << " 人次。\n";
            return;
        }
    }
    std::cout << "未找到日期为 " << line << " 的进出记录（0 人次）。\n";
}

void showDormDailyCount(const RecordList& records) {
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法统计。\n";
        return;
    }

    std::cout << "请输入宿舍号（如 7栋 209 或 7栋209，也可只输寝室号 209；输入 0 返回）：";
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\n";
        return;
    }
    line = trim(line);
    if (line.empty() || line == "0") {
        return;
    }

    std::string building;
    std::string room;
    splitDormInput(line, building, room);

    std::cout << "请输入日期（yyyy-mm-dd，输入 0 返回）：";
    std::string date;
    if (!std::getline(std::cin, date)) {
        std::cout << "\n";
        return;
    }
    date = trim(date);
    if (date.empty() || date == "0") {
        return;
    }

    DormDailyCount result;
    if (!countDormOnDate(records, building, room, date, result)) {
        std::cout << "日期格式不正确，应为 yyyy-mm-dd（例如 2026-12-01）。\n";
        return;
    }
    if (result.totalCount() == 0) {
        std::cout << "未找到 " << date << " 宿舍 " << line << " 的进出记录（0 人次）。\n";
        return;
    }
    std::cout << date << " 宿舍 " << line << "：进 " << result.inCount << " 人次，出 "
              << result.outCount << " 人次，合计 " << result.totalCount() << " 人次。\n";
}

void showStudentStay(const RecordList& records) {
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法统计。\n";
        return;
    }

    std::cout << "请输入学号（例如 250070，输入 0 返回）：";
    std::string studentId;
    if (!std::getline(std::cin, studentId)) {
        std::cout << "\n";
        return;
    }
    studentId = trim(studentId);
    if (studentId.empty() || studentId == "0") {
        return;
    }

    StudentStayStats stats;
    if (!countStudentStay(records, studentId, stats)) {
        std::cout << "未找到学号为\"" << studentId << "\"的进出记录（命中 0 条）。\n";
        return;
    }

    std::cout << "\n【学生信息】学号：" << stats.studentId << "    姓名：" << stats.name
              << "    寝室：" << stats.building << " " << stats.room << "\n";
    std::cout << "进出次数：进 " << stats.inCount << " 次，出 " << stats.outCount << " 次，共 "
              << (stats.inCount + stats.outCount) << " 条记录。\n";
    std::cout << "有效配对：" << stats.pairedCount << " 对；在寝时长合计："
              << formatDurationDetail(stats.totalMinutes) << "。\n";
    std::cout << "未配对记录：进 " << stats.unmatchedIn << " 条，出 " << stats.unmatchedOut
              << " 条（不计入在寝时长）。\n";

    if (stats.pairedCount == 0) {
        std::cout << "该生没有有效的“进—出”配对，无法计算在寝时长。\n";
        return;
    }

    std::cout << "\n--- 有效配对明细 ---\n";
    std::cout << "序号 | 进楼时间（记录编号） | 出楼时间（记录编号） | 时长\n";
    for (std::size_t i = 0; i < stats.sessions.size(); ++i) {
        const StaySession& s = stats.sessions[i];
        std::cout << (i + 1) << " | " << s.inTime << "（" << s.inRecordId << "） | " << s.outTime
                  << "（" << s.outRecordId << "） | " << formatDuration(s.minutes) << "\n";
        if ((i + 1) % kPageSize == 0 && i + 1 < stats.sessions.size()) {
            if (!pageBreak()) {
                return;
            }
        }
    }

    std::vector<DailyStay> days;
    summarizeStayByDate(stats, days);
    std::cout << "\n--- 按进楼日期汇总在寝时长 ---\n";
    std::cout << "日期 | 配对数 | 在寝时长\n";
    for (std::size_t i = 0; i < days.size(); ++i) {
        std::cout << days[i].date << " | " << days[i].pairedCount << " | "
                  << formatDuration(days[i].minutes) << "\n";
    }

    std::vector<MonthlyStay> months;
    summarizeStayByMonth(stats, months);
    std::cout << "\n--- 按进楼月份汇总在寝时长 ---\n";
    std::cout << "月份 | 配对数 | 在寝时长\n";
    for (std::size_t i = 0; i < months.size(); ++i) {
        std::cout << months[i].month << " | " << months[i].pairedCount << " | "
                  << formatDuration(months[i].minutes) << "\n";
    }
    std::cout << "说明：只有相邻的“进”紧跟“出”才计入；跨天或跨月的配对整段计入进楼当天/当月。\n";
}

} // namespace

// ==================== 对外接口 ====================

void countDaily(const RecordList& records, std::vector<DailyCount>& days) {
    days.clear();
    std::map<std::string, DailyCount> grouped;
    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        const Record& r = cur->data;
        if (r.time.size() < 10) {
            continue;
        }
        const std::string date = r.time.substr(0, 10);
        DailyCount& d = grouped[date];
        d.date = date;
        if (r.type == "进") {
            ++d.inCount;
        } else if (r.type == "出") {
            ++d.outCount;
        }
    }
    for (std::map<std::string, DailyCount>::const_iterator it = grouped.begin();
         it != grouped.end(); ++it) {
        days.push_back(it->second);
    }
}

bool countDormOnDate(const RecordList& records, const std::string& building,
                     const std::string& room, const std::string& date,
                     DormDailyCount& result) {
    result = DormDailyCount();
    if (!isValidDate(date)) {
        return false;
    }
    result.building = building;
    result.room = room;
    result.date = date;

    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        const Record& r = cur->data;
        if (!building.empty() && r.building != building) {
            continue;
        }
        if (!room.empty() && r.room != room) {
            continue;
        }
        if (r.time.size() < 10 || r.time.substr(0, 10) != date) {
            continue;
        }
        if (r.type == "进") {
            ++result.inCount;
        } else if (r.type == "出") {
            ++result.outCount;
        }
    }
    return true;
}

bool countStudentStay(const RecordList& records, const std::string& studentId,
                      StudentStayStats& result) {
    result = StudentStayStats();
    std::vector<const Record*> list;
    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        if (cur->data.studentId == studentId) {
            list.push_back(&cur->data);
        }
    }
    if (list.empty()) {
        return false;
    }

    result.studentId = studentId;
    result.name = list[0]->name;
    result.building = list[0]->building;
    result.room = list[0]->room;
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i]->type == "进") {
            ++result.inCount;
        } else if (list[i]->type == "出") {
            ++result.outCount;
        }
    }

    std::sort(list.begin(), list.end(), [](const Record* a, const Record* b) {
        if (a->time != b->time) {
            return a->time < b->time;
        }
        return a->recordId < b->recordId;
    });

    // 只有相邻的“进 -> 出”才作为一对有效配对；其余记录只计数，不计时长。
    std::size_t i = 0;
    while (i < list.size()) {
        if (list[i]->type == "进" && i + 1 < list.size() && list[i + 1]->type == "出") {
            const long long start = absoluteMinutes(list[i]->time);
            const long long end = absoluteMinutes(list[i + 1]->time);
            if (start >= 0 && end >= 0 && end >= start) {
                StaySession session;
                session.inRecordId = list[i]->recordId;
                session.inTime = list[i]->time;
                session.outRecordId = list[i + 1]->recordId;
                session.outTime = list[i + 1]->time;
                session.minutes = static_cast<int>(end - start);
                result.sessions.push_back(session);
                result.totalMinutes += session.minutes;
                i += 2;
                continue;
            }
        }
        ++i;
    }

    result.pairedCount = static_cast<int>(result.sessions.size());
    result.unmatchedIn = result.inCount - result.pairedCount;
    result.unmatchedOut = result.outCount - result.pairedCount;
    return true;
}

void summarizeStayByDate(const StudentStayStats& stats, std::vector<DailyStay>& days) {
    days.clear();
    std::map<std::string, DailyStay> grouped;
    for (std::size_t i = 0; i < stats.sessions.size(); ++i) {
        const StaySession& s = stats.sessions[i];
        if (s.inTime.size() < 10) {
            continue;
        }
        const std::string date = s.inTime.substr(0, 10);
        DailyStay& d = grouped[date];
        d.date = date;
        d.minutes += s.minutes;
        ++d.pairedCount;
    }
    for (std::map<std::string, DailyStay>::const_iterator it = grouped.begin();
         it != grouped.end(); ++it) {
        days.push_back(it->second);
    }
}

void summarizeStayByMonth(const StudentStayStats& stats, std::vector<MonthlyStay>& months) {
    months.clear();
    std::map<std::string, MonthlyStay> grouped;
    for (std::size_t i = 0; i < stats.sessions.size(); ++i) {
        const StaySession& s = stats.sessions[i];
        if (s.inTime.size() < 7) {
            continue;
        }
        const std::string month = s.inTime.substr(0, 7);
        MonthlyStay& m = grouped[month];
        m.month = month;
        m.minutes += s.minutes;
        ++m.pairedCount;
    }
    for (std::map<std::string, MonthlyStay>::const_iterator it = grouped.begin();
         it != grouped.end(); ++it) {
        months.push_back(it->second);
    }
}

void statisticsMenu(const RecordList& records) {
    while (true) {
        std::cout << "\n---------- 统计分析 ----------\n";
        std::cout << "  1. 每日进出人次（全部日期）\n";
        std::cout << "  2. 指定日期进出人次\n";
        std::cout << "  3. 某寝室某日进出人次\n";
        std::cout << "  4. 某学生进出次数与在寝时长\n";
        std::cout << "  0. 返回主菜单\n";
        std::cout << "请选择：";

        int choice = readChoice();
        if (choice == kInputEnd) {
            return;
        }
        if (choice == kInputError) {
            continue;
        }

        if (choice == 0) {
            return;
        } else if (choice == 1) {
            showDailyCounts(records);
        } else if (choice == 2) {
            showDailyCountForDate(records);
        } else if (choice == 3) {
            showDormDailyCount(records);
        } else if (choice == 4) {
            showStudentStay(records);
        } else {
            std::cout << "没有这个选项，请重新选择。\n";
        }
    }
}
