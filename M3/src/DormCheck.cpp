#include "DormCheck.h"

#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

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

bool digitsAt(const std::string& s, std::size_t pos, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        if (s[pos + i] < '0' || s[pos + i] > '9') {
            return false;
        }
    }
    return true;
}

// 记录 a 是否比 b 更晚（时间相同按编号比较）
bool isLater(const Record* a, const Record* b) {
    if (b == NULL) {
        return true;
    }
    if (a->time != b->time) {
        return a->time > b->time;
    }
    return a->recordId > b->recordId;
}

struct StudentState {
    const Record* before; // 查寝时间点及之前的最后一条记录
    const Record* latest; // 全部记录中的最后一条，用于取学生姓名等属性

    StudentState() : before(NULL), latest(NULL) {}
};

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

} // namespace

bool isValidCheckTime(const std::string& t) {
    if (t.size() != 16) {
        return false;
    }
    if (t[4] != '-' || t[7] != '-' || t[10] != ' ' || t[13] != ':') {
        return false;
    }
    if (!digitsAt(t, 0, 4) || !digitsAt(t, 5, 2) || !digitsAt(t, 8, 2) ||
        !digitsAt(t, 11, 2) || !digitsAt(t, 14, 2)) {
        return false;
    }

    int year = (t[0] - '0') * 1000 + (t[1] - '0') * 100 + (t[2] - '0') * 10 + (t[3] - '0');
    int month = (t[5] - '0') * 10 + (t[6] - '0');
    int day = (t[8] - '0') * 10 + (t[9] - '0');
    int hour = (t[11] - '0') * 10 + (t[12] - '0');
    int minute = (t[14] - '0') * 10 + (t[15] - '0');

    if (year < 1) {
        return false;
    }
    if (month < 1 || month > 12) {
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        return false;
    }
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        return false;
    }
    return true;
}

void runDormCheck(const RecordList& records, const std::string& checkTime,
                  std::vector<DormCheckEntry>& entries) {
    entries.clear();
    if (!isValidCheckTime(checkTime)) {
        return;
    }

    std::map<std::string, StudentState> states;
    for (const RecordNode* cur = records.head; cur != NULL; cur = cur->next) {
        const Record& r = cur->data;
        StudentState& state = states[r.studentId];
        if (isLater(&r, state.latest)) {
            state.latest = &r;
        }
        if (r.time <= checkTime && isLater(&r, state.before)) {
            state.before = &r;
        }
    }

    for (std::map<std::string, StudentState>::const_iterator it = states.begin();
         it != states.end(); ++it) {
        const StudentState& state = it->second;
        const Record* profile = state.before != NULL ? state.before : state.latest;

        DormCheckEntry entry;
        entry.studentId = it->first;
        if (profile != NULL) {
            entry.name = profile->name;
            entry.gender = profile->gender;
            entry.college = profile->college;
            entry.building = profile->building;
            entry.room = profile->room;
        }
        if (state.before != NULL) {
            entry.lastTime = state.before->time;
            entry.lastType = state.before->type;
            entry.status = (state.before->type == "进") ? "在寝" : "外出";
        } else {
            entry.status = "无记录";
        }
        entries.push_back(entry);
    }

    std::sort(entries.begin(), entries.end(), [](const DormCheckEntry& a, const DormCheckEntry& b) {
        if (a.building != b.building) {
            return a.building < b.building;
        }
        if (a.room != b.room) {
            return a.room < b.room;
        }
        return a.studentId < b.studentId;
    });
}

void summarizeDormCheck(const std::vector<DormCheckEntry>& entries,
                        DormCheckSummary& summary) {
    summary = DormCheckSummary();
    summary.total = static_cast<int>(entries.size());
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].status == "在寝") {
            ++summary.inDorm;
        } else if (entries[i].status == "外出") {
            ++summary.outDorm;
        } else if (entries[i].status == "无记录") {
            ++summary.noRecord;
        }
    }
}

bool exportDormCheck(const std::string& path, const std::vector<DormCheckEntry>& entries,
                     const std::string& checkTime, const DormCheckSummary& summary,
                     std::string& message) {
    std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        message = "导出失败：无法打开文件 " + path;
        return false;
    }

    // UTF-8 BOM，便于 Excel 识别中文
    out << "\xEF\xBB\xBF";
    out << "查寝时间," << csvField(checkTime) << '\n';
    out << "学生总数," << summary.total << '\n';
    out << "在寝," << summary.inDorm << '\n';
    out << "外出," << summary.outDorm << '\n';
    out << "无记录," << summary.noRecord << '\n';
    out << '\n';
    out << "学号,姓名,性别,学院,寝室楼,寝室号,状态,最后记录时间,最后记录类型\n";
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const DormCheckEntry& x = entries[i];
        out << csvField(x.studentId) << ',' << csvField(x.name) << ',' << csvField(x.gender)
            << ',' << csvField(x.college) << ',' << csvField(x.building) << ','
            << csvField(x.room) << ',' << csvField(x.status) << ','
            << csvField(x.lastTime) << ',' << csvField(x.lastType) << '\n';
    }
    out.close();
    if (out.fail()) {
        message = "导出失败：写入文件出错 " + path;
        return false;
    }

    std::ostringstream text;
    text << "已导出 " << entries.size() << " 条查寝结果到 " << path;
    message = text.str();
    return true;
}
