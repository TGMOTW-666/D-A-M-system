#include "Warning.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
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

// 按学生分组，组内按时间升序；时间相同再按编号排，保证结果稳定。
void collectByStudent(const RecordList& records,
                      std::map<std::string, std::vector<const Record*> >& byStudent) {
    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        byStudent[cur->data.studentId].push_back(&cur->data);
    }
    for (std::map<std::string, std::vector<const Record*> >::iterator it = byStudent.begin();
         it != byStudent.end(); ++it) {
        std::vector<const Record*>& list = it->second;
        std::sort(list.begin(), list.end(), [](const Record* a, const Record* b) {
            if (a->time != b->time) {
                return a->time < b->time;
            }
            return a->recordId < b->recordId;
        });
    }
}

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

// 求后一天，输入日期已按格式校验过
std::string nextDate(const std::string& date) {
    if (date.size() != 10) {
        return std::string();
    }
    int year = toInt(date, 0, 4);
    int month = toInt(date, 5, 2);
    int day = toInt(date, 8, 2);
    ++day;
    if (day > daysInMonth(year, month)) {
        day = 1;
        ++month;
        if (month > 12) {
            month = 1;
            ++year;
        }
    }
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", year, month, day);
    return std::string(buf);
}

std::string csvField(const std::string& s) {
    bool needQuote = s.find(',') != std::string::npos ||
                     s.find('"') != std::string::npos ||
                     s.find('\n') != std::string::npos ||
                     s.find('\r') != std::string::npos;
    if (!needQuote) {
        return s;
    }
    std::string out = "\"";
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '"') {
            out += "\"\"";
        } else {
            out += s[i];
        }
    }
    out += '"';
    return out;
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

void showPairingIssues(const RecordList& records) {
    std::vector<PairingIssue> issues;
    findPairingIssues(records, issues);

    if (issues.empty()) {
        std::cout << "未找到疑似漏登记的记录。\n";
        return;
    }

    std::set<std::string> students;
    for (std::size_t i = 0; i < issues.size(); ++i) {
        students.insert(issues[i].studentId);
    }
    std::cout << "共发现 " << issues.size() << " 处相邻记录连续同类型（涉及 "
              << students.size() << " 人）：\n";
    std::cout << "学号 | 姓名 | 寝室楼 | 寝室号 | 上一条（时间/编号） | 当前（时间/编号） | 连续类型\n";

    for (std::size_t i = 0; i < issues.size(); ++i) {
        const PairingIssue& x = issues[i];
        std::cout << x.studentId << " | " << x.name << " | " << x.building << " | " << x.room
                  << " | " << x.prevTime << "/" << x.prevRecordId
                  << " | " << x.currTime << "/" << x.currRecordId
                  << " | " << x.type << "\n";
        if ((i + 1) % kPageSize == 0 && i + 1 < issues.size()) {
            if (!pageBreak()) {
                return;
            }
        }
    }
}

void showWarningList(const RecordList& records) {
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
    std::cout << "晚归 " << lateStudents.size() << " 人；疑似未归 "
              << unreturnedStudents.size() << " 人；共 " << items.size() << " 条预警记录。\n";
    std::cout << "类型 | 日期 | 学号 | 姓名 | 寝室楼 | 寝室号 | 时间 | 说明\n";

    for (std::size_t i = 0; i < items.size(); ++i) {
        const WarningItem& x = items[i];
        std::cout << x.kind << " | " << x.date << " | " << x.studentId << " | " << x.name
                  << " | " << x.building << " | " << x.room << " | " << x.time
                  << " | " << x.detail << "\n";
        if ((i + 1) % kPageSize == 0 && i + 1 < items.size()) {
            if (!pageBreak()) {
                return;
            }
        }
    }
}

void exportFromMenu(const RecordList& records) {
    std::string path;
    std::cout << "导出路径（直接回车使用 warning_list.txt）：";
    if (!std::getline(std::cin, path)) {
        std::cout << "\n输入结束，已取消导出。\n";
        return;
    }
    path = trim(path);
    if (path.empty()) {
        path = "warning_list.txt";
    }

    std::string message;
    exportWarningList(path, records, message);
    std::cout << message << "\n";
}

} // namespace

void findPairingIssues(const RecordList& records, std::vector<PairingIssue>& issues) {
    issues.clear();

    std::map<std::string, std::vector<const Record*> > byStudent;
    collectByStudent(records, byStudent);

    for (std::map<std::string, std::vector<const Record*> >::const_iterator it =
             byStudent.begin();
         it != byStudent.end(); ++it) {
        const std::vector<const Record*>& list = it->second;
        for (std::size_t i = 1; i < list.size(); ++i) {
            if (list[i]->type != list[i - 1]->type) {
                continue;
            }
            PairingIssue issue;
            issue.studentId = list[i]->studentId;
            issue.name = list[i]->name;
            issue.building = list[i]->building;
            issue.room = list[i]->room;
            issue.prevRecordId = list[i - 1]->recordId;
            issue.prevTime = list[i - 1]->time;
            issue.currRecordId = list[i]->recordId;
            issue.currTime = list[i]->time;
            issue.type = list[i]->type;
            issues.push_back(issue);
        }
    }
}

bool checkPairingBeforeRegister(const RecordList& records, const Record& newRec,
                                std::string& message) {
    message.clear();
    if (newRec.studentId.empty()) {
        return false;
    }

    const Record* prev = NULL;
    const Record* next = NULL;
    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        const Record& r = cur->data;
        if (r.studentId != newRec.studentId) {
            continue;
        }
        if (r.time < newRec.time) {
            if (prev == NULL || r.time > prev->time ||
                (r.time == prev->time && r.recordId > prev->recordId)) {
                prev = &r;
            }
        } else {
            if (next == NULL || r.time < next->time ||
                (r.time == next->time && r.recordId < next->recordId)) {
                next = &r;
            }
        }
    }

    std::string detail;
    if (prev != NULL && prev->type == newRec.type) {
        detail += "上一条记录 " + prev->recordId + "（" + prev->time + "）也是「" + newRec.type + "」";
    }
    if (next != NULL && next->type == newRec.type) {
        if (!detail.empty()) {
            detail += "；";
        }
        detail += "下一条记录 " + next->recordId + "（" + next->time + "）也是「" + newRec.type + "」";
    }
    if (detail.empty()) {
        return false;
    }

    message = "疑似漏登记：学号 " + newRec.studentId + " 的相邻记录连续两次为「" +
              newRec.type + "」，" + detail;
    return true;
}

void findWarningList(const RecordList& records, std::vector<WarningItem>& items) {
    items.clear();

    std::map<std::string, std::vector<const Record*> > byStudent;
    collectByStudent(records, byStudent);

    for (std::map<std::string, std::vector<const Record*> >::const_iterator it =
             byStudent.begin();
         it != byStudent.end(); ++it) {
        const std::vector<const Record*>& list = it->second;
        if (list.empty()) {
            continue;
        }

        // 晚归：22:30 及以后发生的“进”
        for (std::size_t i = 0; i < list.size(); ++i) {
            const Record& r = *list[i];
            if (r.type == "进" && r.time.size() >= 16 && r.time.substr(11, 5) >= "22:30") {
                WarningItem item;
                item.kind = "晚归";
                item.date = r.time.substr(0, 10);
                item.studentId = r.studentId;
                item.name = r.name;
                item.building = r.building;
                item.room = r.room;
                item.time = r.time;
                item.detail = "22:30 之后进楼";
                items.push_back(item);
            }
        }

        // 按日期汇总，找“当天只有出、当天没进、次日 06:00 前也没进”的学生
        std::vector<std::string> dates;
        for (std::size_t i = 0; i < list.size(); ++i) {
            const std::string d = list[i]->time.substr(0, 10);
            if (dates.empty() || dates.back() != d) {
                dates.push_back(d);
            }
        }
        for (std::size_t di = 0; di < dates.size(); ++di) {
            const std::string& day = dates[di];
            bool hasOut = false;
            bool hasIn = false;
            std::string lastOutTime;
            for (std::size_t i = 0; i < list.size(); ++i) {
                const Record& r = *list[i];
                if (r.time.substr(0, 10) != day) {
                    continue;
                }
                if (r.type == "出") {
                    hasOut = true;
                    if (r.time > lastOutTime) {
                        lastOutTime = r.time;
                    }
                } else if (r.type == "进") {
                    hasIn = true;
                }
            }
            if (!hasOut || hasIn) {
                continue;
            }

            const std::string next = nextDate(day);
            bool earlyIn = false;
            for (std::size_t i = 0; i < list.size(); ++i) {
                const Record& r = *list[i];
                if (r.type != "进" || r.time.substr(0, 10) != next) {
                    continue;
                }
                if (r.time.substr(11, 5) < "06:00") {
                    earlyIn = true;
                    break;
                }
            }
            if (earlyIn) {
                continue;
            }

            WarningItem item;
            item.kind = "疑似未归";
            item.date = day;
            item.time = lastOutTime;
            item.detail = "当日只有出楼记录，次日 06:00 前无进楼记录";
            // 学生属性从该生任意一条记录取
            item.studentId = list[0]->studentId;
            item.name = list[0]->name;
            item.building = list[0]->building;
            item.room = list[0]->room;
            items.push_back(item);
        }
    }

    std::sort(items.begin(), items.end(), [](const WarningItem& a, const WarningItem& b) {
        if (a.kind != b.kind) {
            return a.kind == "晚归"; // 晚归排在前面
        }
        if (a.date != b.date) {
            return a.date < b.date;
        }
        if (a.studentId != b.studentId) {
            return a.studentId < b.studentId;
        }
        return a.time < b.time;
    });
}

bool exportWarningList(const std::string& path, const RecordList& records,
                       std::string& message) {
    std::vector<WarningItem> items;
    findWarningList(records, items);

    std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        message = "导出失败：无法打开文件 " + path;
        return false;
    }

    // UTF-8 BOM，便于 Excel 直接识别中文
    out << "\xEF\xBB\xBF";
    out << "类型,日期,学号,姓名,寝室楼,寝室号,时间,说明\n";
    for (std::size_t i = 0; i < items.size(); ++i) {
        const WarningItem& x = items[i];
        out << csvField(x.kind) << ',' << csvField(x.date) << ',' << csvField(x.studentId)
            << ',' << csvField(x.name) << ',' << csvField(x.building) << ','
            << csvField(x.room) << ',' << csvField(x.time) << ',' << csvField(x.detail) << '\n';
    }
    out.close();
    if (out.fail()) {
        message = "导出失败：写入文件出错 " + path;
        return false;
    }

    std::ostringstream text;
    text << "已导出 " << items.size() << " 条预警记录到 " << path;
    message = text.str();
    return true;
}

void featureMenu(const RecordList& records) {
    while (true) {
        std::cout << "\n---------- 特色功能 ----------\n";
        std::cout << "  1. 进出配对校验（疑似漏登记）\n";
        std::cout << "  2. 晚归 / 未归预警名单\n";
        std::cout << "  3. 导出预警名单\n";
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
            showPairingIssues(records);
        } else if (choice == 2) {
            showWarningList(records);
        } else if (choice == 3) {
            exportFromMenu(records);
        } else {
            std::cout << "没有这个选项，请重新选择。\n";
        }
    }
}
