#include "FileStorage.h"

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <string>
#include <unordered_set>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

const char* const kDataFilePath = "data/records.csv";
const char* const kDataFileHeader =
    "记录编号,学号,姓名,性别,学院,寝室楼,寝室号,进出类型,时间,事由,值班人";

namespace {

const int kFieldCount = 11;
const char* const kErrorLogPath = "errors.log";

// 一行加载错误，用来写 errors.log
struct RowError {
    int lineNo;
    std::string code;
    std::string desc;
    std::string raw;
};

// 去掉字段首尾的空格和制表符（不改字段中间的内容）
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

// 去掉文件开头的 UTF-8 BOM
void stripBom(std::string& s) {
    if (s.size() >= 3 &&
        static_cast<unsigned char>(s[0]) == 0xEF &&
        static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF) {
        s.erase(0, 3);
    }
}

// 按 UTF-8 码点统计字符数（中文一个字算一个字符）
std::size_t utf8Length(const std::string& s) {
    std::size_t n = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) {
            ++n;
        }
    }
    return n;
}

bool isAsciiAlphaNum(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

// 记录编号：R + 不少于 4 位数字
bool isRecordId(const std::string& id) {
    if (id.size() < 5 || id[0] != 'R') {
        return false;
    }
    for (std::size_t i = 1; i < id.size(); ++i) {
        if (id[i] < '0' || id[i] > '9') {
            return false;
        }
    }
    return true;
}

bool digitsAt(const std::string& s, std::size_t pos, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        if (s[pos + i] < '0' || s[pos + i] > '9') {
            return false;
        }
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

// 时间必须是 YYYY-MM-DD HH:MM，且日期时间真实存在
bool isValidTime(const std::string& t) {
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

std::string quoteValue(const std::string& s) {
    return "\"" + s + "\"";
}

// 按 CSV 规则切分一行，支持双引号包裹和 "" 转义；字段首尾空格去掉。
// 引号必须包住整个字段（引号前允许有首尾空格），闭合引号后只能是空格或逗号。
bool parseCsvLine(const std::string& line, std::vector<std::string>& fields) {
    fields.clear();
    std::string cur;
    bool inQuotes = false;
    bool fieldStart = true; // 当前字段还没有非空白内容
    bool closedQuote = false; // 当前字段的闭合引号已经读入

    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    cur += '"';
                    ++i; // 跳过转义的第二个引号
                } else {
                    inQuotes = false;
                    closedQuote = true;
                }
            } else {
                cur += c;
            }
        } else if (c == ',') {
            fields.push_back(trim(cur));
            cur.clear();
            fieldStart = true;
            closedQuote = false;
        } else if (c == '"' && fieldStart) {
            inQuotes = true; // 跳过字段前导空格后以引号开头
            fieldStart = false;
        } else if (closedQuote) {
            if (c != ' ' && c != '\t') {
                return false; // 闭合引号后出现多余字符
            }
        } else if (fieldStart && (c == ' ' || c == '\t')) {
            // 字段前导空格不写入内容，和读取时要去掉首尾空格的规则一致
        } else {
            cur += c;
            fieldStart = false;
        }
    }

    if (inQuotes) {
        return false; // 引号没有闭合
    }
    fields.push_back(trim(cur));
    return true;
}

// 校验一条记录的全部字段（不含重复编号检查）
bool validateFields(const std::vector<std::string>& f, std::string& code, std::string& desc) {
    if (f[0].empty() || !isRecordId(f[0])) {
        code = "E02";
        desc = "记录编号格式非法: " + quoteValue(f[0]);
        return false;
    }

    if (f[1].empty() || f[1].size() < 4 || f[1].size() > 20) {
        code = "E04";
        desc = "学号非法: " + quoteValue(f[1]);
        return false;
    }
    for (std::size_t i = 0; i < f[1].size(); ++i) {
        if (!isAsciiAlphaNum(f[1][i])) {
            code = "E04";
            desc = "学号非法: " + quoteValue(f[1]);
            return false;
        }
    }

    if (f[2].empty()) {
        code = "E05";
        desc = "必填字段为空: 姓名";
        return false;
    }
    if (utf8Length(f[2]) > 20) {
        code = "E05";
        desc = "字段超长: 姓名";
        return false;
    }

    if (f[3] != "男" && f[3] != "女") {
        code = "E06";
        desc = "性别非法: " + quoteValue(f[3]);
        return false;
    }

    if (f[4].empty()) {
        code = "E05";
        desc = "必填字段为空: 学院";
        return false;
    }
    if (utf8Length(f[4]) > 30) {
        code = "E05";
        desc = "字段超长: 学院";
        return false;
    }

    if (f[5].empty()) {
        code = "E05";
        desc = "必填字段为空: 寝室楼";
        return false;
    }
    if (utf8Length(f[5]) > 10) {
        code = "E05";
        desc = "字段超长: 寝室楼";
        return false;
    }

    if (f[6].empty()) {
        code = "E05";
        desc = "必填字段为空: 寝室号";
        return false;
    }
    if (utf8Length(f[6]) > 10) {
        code = "E05";
        desc = "字段超长: 寝室号";
        return false;
    }

    if (f[7] != "进" && f[7] != "出") {
        code = "E07";
        desc = "进出类型非法: " + quoteValue(f[7]);
        return false;
    }

    if (!isValidTime(f[8])) {
        code = "E08";
        desc = "时间格式错误: " + quoteValue(f[8]);
        return false;
    }

    if (utf8Length(f[9]) > 50) {
        code = "E05";
        desc = "字段超长: 事由";
        return false;
    }

    if (f[10].empty()) {
        code = "E05";
        desc = "必填字段为空: 值班人";
        return false;
    }
    if (utf8Length(f[10]) > 20) {
        code = "E05";
        desc = "字段超长: 值班人";
        return false;
    }

    return true;
}

// 保存时按 CSV 规则给字段加引号
std::string csvEscape(const std::string& field) {
    bool needQuote = field.find(',') != std::string::npos ||
                     field.find('"') != std::string::npos ||
                     field.find('\n') != std::string::npos ||
                     field.find('\r') != std::string::npos;
    if (!needQuote) {
        return field;
    }
    std::string out = "\"";
    for (std::size_t i = 0; i < field.size(); ++i) {
        if (field[i] == '"') {
            out += "\"\"";
        } else {
            out += field[i];
        }
    }
    out += '"';
    return out;
}

// 重写 errors.log：没有错误行时生成空文件
void writeErrorsLog(const std::vector<RowError>& errors) {
    std::ofstream out(kErrorLogPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        return;
    }
    for (const RowError& e : errors) {
        out << e.lineNo << '\t' << e.code << '\t' << e.desc << '\t' << e.raw << '\n';
    }
}

} // namespace

bool validateRecord(const Record& rec, std::string& message) {
    std::vector<std::string> fields(11);
    fields[0] = rec.recordId;
    fields[1] = rec.studentId;
    fields[2] = rec.name;
    fields[3] = rec.gender;
    fields[4] = rec.college;
    fields[5] = rec.building;
    fields[6] = rec.room;
    fields[7] = rec.type;
    fields[8] = rec.time;
    fields[9] = rec.reason;
    fields[10] = rec.dutyPerson;

    std::string code;
    std::string desc;
    if (!validateFields(fields, code, desc)) {
        message = code + " " + desc;
        return false;
    }
    message.clear();
    return true;
}

bool loadFromFile(const std::string& path, RecordList& list, int& okRows, int& badRows) {
    okRows = 0;
    badRows = 0;

    // 每次加载都从空链表开始
    clearList(list);

    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        return false;
    }

    std::string line;
    if (!std::getline(in, line)) {
        // 0 字节文件：空数据集
        writeErrorsLog(std::vector<RowError>());
        return true;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    stripBom(line);

    std::string headerLine = trim(line);
    if (headerLine.empty()) {
        // 第一行是空白：确认后面是否也全是空白
        bool allBlank = true;
        std::string rest;
        while (std::getline(in, rest)) {
            if (!rest.empty() && rest.back() == '\r') {
                rest.pop_back();
            }
            if (!trim(rest).empty()) {
                allBlank = false;
                break;
            }
        }
        if (allBlank) {
            writeErrorsLog(std::vector<RowError>());
            return true;
        }
        writeErrorsLog(std::vector<RowError>()); // 覆盖掉上一次的旧日志
        return false; // 第一行不是表头
    }
    if (headerLine != kDataFileHeader) {
        writeErrorsLog(std::vector<RowError>()); // 覆盖掉上一次的旧日志
        return false; // 表头必须逐字一致
    }

    std::vector<RowError> errors;
    std::unordered_set<std::string> seen;
    int lineNo = 1; // 表头是第 1 行

    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue; // 空行跳过，不计成功也不计错误
        }

        std::vector<std::string> fields;
        bool parsed = parseCsvLine(line, fields);
        if (!parsed || static_cast<int>(fields.size()) != kFieldCount) {
            errors.push_back({lineNo, "E01",
                              "字段数量为 " + std::to_string(fields.size()) + "，应为 11", line});
            continue;
        }

        std::string code;
        std::string desc;
        if (!validateFields(fields, code, desc)) {
            errors.push_back({lineNo, code, desc, line});
            continue;
        }

        if (seen.find(fields[0]) != seen.end()) {
            errors.push_back({lineNo, "E03", "记录编号重复: " + quoteValue(fields[0]), line});
            continue;
        }

        Record rec;
        rec.recordId = fields[0];
        rec.studentId = fields[1];
        rec.name = fields[2];
        rec.gender = fields[3];
        rec.college = fields[4];
        rec.building = fields[5];
        rec.room = fields[6];
        rec.type = fields[7];
        rec.time = fields[8];
        rec.reason = fields[9];
        rec.dutyPerson = fields[10];

        if (!addRecord(list, rec)) {
            // 正常情况下不会走到这里，兜底当错误行处理
            errors.push_back({lineNo, "E02", "记录编号格式非法: " + quoteValue(fields[0]), line});
            continue;
        }

        seen.insert(fields[0]);
        ++okRows;
    }

    badRows = static_cast<int>(errors.size());
    writeErrorsLog(errors);
    return true;
}

bool saveToFile(const std::string& path, const RecordList& list) {
    const std::string tmpPath = path + ".tmp";

    std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    out << kDataFileHeader << '\n';
    for (RecordNode* cur = list.head; cur != nullptr; cur = cur->next) {
        const Record& r = cur->data;
        out << csvEscape(r.recordId) << ','
            << csvEscape(r.studentId) << ','
            << csvEscape(r.name) << ','
            << csvEscape(r.gender) << ','
            << csvEscape(r.college) << ','
            << csvEscape(r.building) << ','
            << csvEscape(r.room) << ','
            << csvEscape(r.type) << ','
            << csvEscape(r.time) << ','
            << csvEscape(r.reason) << ','
            << csvEscape(r.dutyPerson) << '\n';
    }

    out.flush();
    if (!out.good()) {
        out.close();
        std::remove(tmpPath.c_str());
        return false;
    }
    out.close();
    if (out.fail()) {
        std::remove(tmpPath.c_str());
        return false;
    }

    // 用临时文件原子替换目标文件；替换失败时保留原文件，只清理临时文件。
#ifdef _WIN32
    bool replaced = MoveFileExA(tmpPath.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    bool replaced = std::rename(tmpPath.c_str(), path.c_str()) == 0;
#endif
    if (!replaced) {
        std::remove(tmpPath.c_str());
        return false;
    }
    return true;
}
