#include "SortStats.h"

#include "Warning.h"

#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <vector>

namespace {

const int kInputEnd = -1;
const int kInputError = -2;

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

bool readText(const char* prompt, std::string& value) {
    std::cout << prompt;
    if (!std::getline(std::cin, value)) {
        std::cout << "\n输入结束。\n";
        return false;
    }
    value = trim(value);
    return true;
}

bool readDigits(const std::string& s, std::size_t pos, std::size_t len, int& value) {
    value = 0;
    for (std::size_t i = 0; i < len; ++i) {
        char c = s[pos + i];
        if (c < '0' || c > '9') {
            return false;
        }
        value = value * 10 + (c - '0');
    }
    return true;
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

bool parseDateParts(const std::string& date, int& year, int& month, int& day) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    if (!readDigits(date, 0, 4, year) || !readDigits(date, 5, 2, month) ||
        !readDigits(date, 8, 2, day)) {
        return false;
    }
    return month >= 1 && month <= 12 && day >= 1 && day <= daysInMonth(year, month);
}

bool parseDateTime(const std::string& text, int& year, int& month, int& day,
                   int& hour, int& minute) {
    if (text.size() != 16 || text[10] != ' ' || text[13] != ':') {
        return false;
    }
    if (!parseDateParts(text.substr(0, 10), year, month, day)) {
        return false;
    }
    if (!readDigits(text, 11, 2, hour) || !readDigits(text, 14, 2, minute)) {
        return false;
    }
    return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

long long daysFromCivil(int year, int month, int day) {
    int y = year - (month <= 2 ? 1 : 0);
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = static_cast<unsigned>(y - era * 400);
    unsigned mp = static_cast<unsigned>(month > 2 ? month - 3 : month + 9);
    unsigned doy = (153 * mp + 2) / 5 + static_cast<unsigned>(day - 1);
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return static_cast<long long>(era) * 146097LL + static_cast<long long>(doe) - 719468LL;
}

long long textToMinutes(const std::string& text) {
    int year = 0, month = 0, day = 0, hour = 0, minute = 0;
    if (!parseDateTime(text, year, month, day, hour, minute)) {
        return -1;
    }
    return daysFromCivil(year, month, day) * 1440LL + hour * 60 + minute;
}

void showDailyStat(const RecordList& records) {
    std::string date;
    if (!readText("请输入日期（YYYY-MM-DD）：", date)) {
        return;
    }
    if (!isValidDateText(date)) {
        std::cout << "日期格式应为 YYYY-MM-DD，且日期必须真实存在。\n";
        return;
    }

    DailyStat stat;
    getDailyStat(records, date, stat);
    int total = stat.inCount + stat.outCount;
    if (total == 0) {
        std::cout << date << " 没有进出记录。\n";
        return;
    }
    std::cout << date << "：进 " << stat.inCount << " 人次，出 " << stat.outCount
              << " 人次，共 " << total << " 人次。\n";
}

void showDormDailyStat(const RecordList& records) {
    std::string building;
    std::string room;
    std::string date;
    if (!readText("请输入寝室楼（如 7栋）：", building) || !readText("请输入寝室号：", room) ||
        !readText("请输入日期（YYYY-MM-DD）：", date)) {
        return;
    }
    if (building.empty() || room.empty()) {
        std::cout << "寝室楼和寝室号不能为空。\n";
        return;
    }
    if (!isValidDateText(date)) {
        std::cout << "日期格式应为 YYYY-MM-DD，且日期必须真实存在。\n";
        return;
    }

    DormDailyStat stat;
    getDormDailyStat(records, building, room, date, stat);
    int total = stat.inCount + stat.outCount;
    if (total == 0) {
        std::cout << building << " " << room << " 在 " << date << " 没有进出记录。\n";
        return;
    }
    std::cout << building << " " << room << "，" << date << "：进 " << stat.inCount
              << " 人次，出 " << stat.outCount << " 人次，共 " << total << " 人次。\n";
}

void showStudentStayStat(const RecordList& records) {
    std::string studentId;
    if (!readText("请输入学号：", studentId)) {
        return;
    }
    if (studentId.empty()) {
        std::cout << "学号不能为空。\n";
        return;
    }

    StudentStayStat stat;
    if (!getStudentStayStat(records, studentId, stat)) {
        std::cout << "未找到学号 " << studentId << " 的进出记录。\n";
        return;
    }
    int total = stat.inCount + stat.outCount;
    std::cout << "学号：" << stat.studentId << "\n";
    std::cout << "姓名：" << stat.name << "\n";
    std::cout << "寝室：" << stat.building << " " << stat.room << "\n";
    std::cout << "进出记录：" << total << " 条（进 " << stat.inCount << " 次，出 "
              << stat.outCount << " 次）\n";
    std::cout << "有效配对：" << stat.pairCount << " 对，未成对记录："
              << total - stat.pairCount * 2 << " 条\n";
    std::cout << "在寝总时长：" << formatStayDuration(stat.totalMinutes) << "\n";

    if (!stat.pairs.empty()) {
        std::vector<StayPeriodTotal> days;
        summarizeStayByDay(stat, days);
        std::cout << "\n按进楼日期汇总在寝时长：\n";
        std::cout << "日期 | 配对数 | 在寝时长\n";
        for (std::size_t i = 0; i < days.size(); ++i) {
            std::cout << days[i].period << " | " << days[i].pairCount << " | "
                      << formatStayDuration(days[i].minutes) << "\n";
        }

        std::vector<StayPeriodTotal> months;
        summarizeStayByMonth(stat, months);
        std::cout << "\n按进楼月份汇总在寝时长：\n";
        std::cout << "月份 | 配对数 | 在寝时长\n";
        for (std::size_t i = 0; i < months.size(); ++i) {
            std::cout << months[i].period << " | " << months[i].pairCount << " | "
                      << formatStayDuration(months[i].minutes) << "\n";
        }
        std::cout << "说明：只有相邻的“进→出”计入；跨天或跨月的配对整段计入进楼当天/当月。\n";
    }
}

void showWarningSummary(const RecordList& records) {
    std::vector<WarningItem> items;
    findWarningList(records, items);
    if (items.empty()) {
        std::cout << "未发现晚归或疑似未归人员。\n";
        return;
    }

    std::set<std::string> lateStudents;
    std::set<std::string> unreturnedStudents;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].kind == "晚归") {
            lateStudents.insert(items[i].studentId);
        } else {
            unreturnedStudents.insert(items[i].studentId);
        }
    }
    std::cout << "晚归 " << lateStudents.size() << " 人，疑似未归 "
              << unreturnedStudents.size() << " 人，共 " << items.size()
              << " 条预警记录。\n";
}

void showSortStatsMenu() {
    std::cout << "\n---------- 排序与统计 ----------\n";
    std::cout << "  1. 按时间升序排序\n";
    std::cout << "  2. 按时间降序排序\n";
    std::cout << "  3. 按学号升序排序\n";
    std::cout << "  4. 按寝室号升序排序\n";
    std::cout << "  5. 按日期统计进出人次\n";
    std::cout << "  6. 按寝室和日期统计进出人次\n";
    std::cout << "  7. 按学生统计进出次数和在寝时长\n";
    std::cout << "  8. 晚归 / 未归人数统计\n";
    std::cout << "  0. 返回主菜单\n";
    std::cout << "请选择：";
}

} // namespace

bool isValidDateText(const std::string& date) {
    int year = 0, month = 0, day = 0;
    return parseDateParts(date, year, month, day);
}

bool getDailyStat(const RecordList& records, const std::string& date, DailyStat& stat) {
    stat.date = date;
    stat.inCount = 0;
    stat.outCount = 0;
    if (!isValidDateText(date)) {
        return false;
    }

    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        const Record& r = cur->data;
        if (r.time.size() < 10 || r.time.compare(0, 10, date) != 0) {
            continue;
        }
        if (r.type == "进") {
            ++stat.inCount;
        } else if (r.type == "出") {
            ++stat.outCount;
        }
    }
    return true;
}

bool getDormDailyStat(const RecordList& records, const std::string& building,
                      const std::string& room, const std::string& date,
                      DormDailyStat& stat) {
    stat.building = building;
    stat.room = room;
    stat.date = date;
    stat.inCount = 0;
    stat.outCount = 0;
    if (!isValidDateText(date)) {
        return false;
    }

    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        const Record& r = cur->data;
        if (r.building != building || r.room != room || r.time.size() < 10 ||
            r.time.compare(0, 10, date) != 0) {
            continue;
        }
        if (r.type == "进") {
            ++stat.inCount;
        } else if (r.type == "出") {
            ++stat.outCount;
        }
    }
    return true;
}

bool getStudentStayStat(const RecordList& records, const std::string& studentId,
                        StudentStayStat& stat) {
    stat.studentId = studentId;
    stat.name.clear();
    stat.building.clear();
    stat.room.clear();
    stat.inCount = 0;
    stat.outCount = 0;
    stat.pairCount = 0;
    stat.totalMinutes = 0;
    stat.pairs.clear();

    if (studentId.empty()) {
        return false;
    }

    std::vector<const Record*> list;
    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        if (cur->data.studentId == studentId) {
            list.push_back(&cur->data);
        }
    }
    if (list.empty()) {
        return false;
    }

    std::sort(list.begin(), list.end(), [](const Record* a, const Record* b) {
        if (a->time != b->time) {
            return a->time < b->time;
        }
        return a->recordId < b->recordId;
    });

    stat.name = list[0]->name;
    stat.building = list[0]->building;
    stat.room = list[0]->room;
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i]->type == "进") {
            ++stat.inCount;
        } else if (list[i]->type == "出") {
            ++stat.outCount;
        }
    }

    // 只配对时间上相邻的“进 → 出”，未成对记录不估算时长
    std::size_t i = 0;
    while (i + 1 < list.size()) {
        if (list[i]->type == "进" && list[i + 1]->type == "出") {
            long long inMinutes = textToMinutes(list[i]->time);
            long long outMinutes = textToMinutes(list[i + 1]->time);
            if (inMinutes >= 0 && outMinutes >= inMinutes) {
                StayPair pair;
                pair.inTime = list[i]->time;
                pair.outTime = list[i + 1]->time;
                pair.minutes = outMinutes - inMinutes;
                stat.pairs.push_back(pair);
                stat.totalMinutes += pair.minutes;
            }
            i += 2;
        } else {
            ++i;
        }
    }
    stat.pairCount = static_cast<int>(stat.pairs.size());
    return true;
}

void summarizeStayByDay(const StudentStayStat& stat, std::vector<StayPeriodTotal>& days) {
    days.clear();
    std::map<std::string, StayPeriodTotal> grouped;
    for (std::size_t i = 0; i < stat.pairs.size(); ++i) {
        const StayPair& pair = stat.pairs[i];
        if (pair.inTime.size() < 10) {
            continue;
        }
        const std::string date = pair.inTime.substr(0, 10);
        StayPeriodTotal& total = grouped[date];
        total.period = date;
        total.minutes += pair.minutes;
        ++total.pairCount;
    }
    for (std::map<std::string, StayPeriodTotal>::const_iterator it = grouped.begin();
         it != grouped.end(); ++it) {
        days.push_back(it->second);
    }
}

void summarizeStayByMonth(const StudentStayStat& stat, std::vector<StayPeriodTotal>& months) {
    months.clear();
    std::map<std::string, StayPeriodTotal> grouped;
    for (std::size_t i = 0; i < stat.pairs.size(); ++i) {
        const StayPair& pair = stat.pairs[i];
        if (pair.inTime.size() < 7) {
            continue;
        }
        const std::string month = pair.inTime.substr(0, 7);
        StayPeriodTotal& total = grouped[month];
        total.period = month;
        total.minutes += pair.minutes;
        ++total.pairCount;
    }
    for (std::map<std::string, StayPeriodTotal>::const_iterator it = grouped.begin();
         it != grouped.end(); ++it) {
        months.push_back(it->second);
    }
}

std::string formatStayDuration(long long minutes) {
    if (minutes < 0) {
        minutes = 0;
    }
    long long hours = minutes / 60;
    long long rest = minutes % 60;
    std::ostringstream out;
    if (hours > 0) {
        out << hours << " 小时";
        if (rest > 0) {
            out << " " << rest << " 分钟";
        }
    } else {
        out << rest << " 分钟";
    }
    return out.str();
}

void sortStatsMenu(RecordList& records, bool& modified) {
    while (true) {
        showSortStatsMenu();
        int choice = readChoice();
        if (choice == kInputEnd) {
            return;
        }
        if (choice == kInputError) {
            continue;
        }

        if (choice == 0) {
            return;
        } else if (choice >= 1 && choice <= 4) {
            if (records.count < 2) {
                std::cout << "记录不足 2 条，无需排序。\n";
                continue;
            }
            SortField field = SORT_BY_TIME;
            bool descending = false;
            if (choice == 1) {
                field = SORT_BY_TIME;
                descending = false;
                std::cout << "按时间升序";
            } else if (choice == 2) {
                field = SORT_BY_TIME;
                descending = true;
                std::cout << "按时间降序";
            } else if (choice == 3) {
                field = SORT_BY_STUDENT_ID;
                std::cout << "按学号升序";
            } else {
                field = SORT_BY_ROOM;
                std::cout << "按寝室号升序";
            }
            sortRecords(records, field, descending);
            modified = true;
            std::cout << "排序完成，共 " << records.count << " 条记录。保存或退出时会写入文件。\n";
        } else if (choice == 5) {
            showDailyStat(records);
        } else if (choice == 6) {
            showDormDailyStat(records);
        } else if (choice == 7) {
            showStudentStayStat(records);
        } else if (choice == 8) {
            showWarningSummary(records);
        } else {
            std::cout << "没有这个选项，请重新选择。\n";
        }
    }
}
