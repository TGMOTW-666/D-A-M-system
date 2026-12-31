// ============================================================
//  D-A-M-system 数据搜索模块（M1 查询图完整实现：多索引查询、排序、导出、统计）
//
//  依据 M1《数据查询功能模块图》实现以下入口（数据模型以现行 11 列 records.csv 为准）：
//    ① 学生信息查询：按姓名（模糊）、按学号（精确）、按学号前缀、
//                    按宿舍号（寝室楼+寝室号）、按性别、宿舍+性别组合
//    ② 进出记录查询：按日期范围、在寝状态（每人取最后一条记录：进=在寝，出=外出）
//    ③ 结果集：结果集链表只存指针；按学号插入排序；分页查看（每页 10 条）；导出 txt
//    ④ 统计：按宿舍统计人数、在寝、外出
//    * 命中条数提示；0 条时提示"未找到…"
//    * 子菜单可反复操作，选 0 返回上级菜单；非法输入不会死循环
//
//  运行（在仓库根目录）：
//    build/data_search.exe              默认读取 data/records.csv
//    build/data_search.exe 其他文件.csv  指定数据文件
//
//  合并进主程序时用 -DDAM_SEARCH_NO_MAIN 屏蔽本文件自带的 main，
//  然后在主菜单里调用 dataSearchMenu(records)。
// ============================================================

#include "DataSearch.h"

#include <cctype>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

// ==================== 输出对齐辅助 ====================

// 计算字符串在控制台上占用的列数（中文占 2 列，UTF-8 三字节汉字）
int textWidth(const std::string& s) {
    int w = 0;
    for (std::size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            w += 1;
            i += 1;
        } else if (c >= 0xE0) {
            w += 2;
            i += 3;
        } else {
            w += 2;
            i += 2;
        }
    }
    return w;
}

// 左对齐补空格，保证表格列对齐
std::string padRight(const std::string& s, int width) {
    std::string r = s;
    int w = textWidth(s);
    while (w < width) {
        r += ' ';
        ++w;
    }
    return r;
}

// 去掉首尾的空格和制表符
std::string trimCopy(const std::string& s) {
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

// 日期格式校验：yyyy-mm-dd，并且必须是真实存在的日期（考虑大小月和闰年）
bool isValidDate(const std::string& d) {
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
    int year = (d[0] - '0') * 1000 + (d[1] - '0') * 100 + (d[2] - '0') * 10 + (d[3] - '0');
    int month = (d[5] - '0') * 10 + (d[6] - '0');
    int day = (d[8] - '0') * 10 + (d[9] - '0');
    if (month < 1 || month > 12 || day < 1) {
        return false;
    }

    static const int kDaysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = kDaysInMonth[month - 1];
    bool leapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (month == 2 && leapYear) {
        maxDay = 29;
    }
    return day <= maxDay;
}

// 把宿舍输入拆成寝室楼和寝室号（"栋"在 UTF-8 里占 3 个字节）：
//   "7栋 209" / "7栋209" -> building = "7栋", room = "209"
//   "209"                -> building = ""（不限楼栋）, room = "209"
//   "7栋"                -> building = "7栋", room = ""（该楼栋全部）
void splitDormInput(const std::string& input, std::string& building, std::string& room) {
    building.clear();
    room.clear();
    const std::string unit = "栋";
    std::size_t pos = input.find(unit);
    if (pos != std::string::npos) {
        // 楼栋部分去掉中间的空格/制表符，容忍 "7 栋 209" 这种写法
        std::string rawBuilding = input.substr(0, pos + unit.size());
        building.clear();
        for (std::size_t i = 0; i < rawBuilding.size(); ++i) {
            if (rawBuilding[i] != ' ' && rawBuilding[i] != '\t') {
                building += rawBuilding[i];
            }
        }
        room = trimCopy(input.substr(pos + unit.size()));
    } else {
        room = input;
    }
}

#ifdef _WIN32
// UTF-8 字符串转宽字符：Windows 下文件名要用宽字符，中文文件名才不会乱码
std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) {
        return std::wstring();
    }
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (len <= 0) {
        return std::wstring();
    }
    std::wstring w(static_cast<std::size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &w[0], len);
    return w;
}
#endif

// 文件是否已经存在（Windows 下用宽字符 API，中文文件名也能正确判断）
bool fileExists(const std::string& fileName) {
#ifdef _WIN32
    std::wstring wide = utf8ToWide(fileName);
    if (wide.empty()) {
        return false;
    }
    return GetFileAttributesW(wide.c_str()) != INVALID_FILE_ATTRIBUTES;
#else
    std::ifstream probe(fileName.c_str());
    return probe.good();
#endif
}

} // namespace

// ==================== 结果集链表 ====================

struct SearchResult;
void clearSearchResult(SearchResult& result);   // 定义见下方，析构函数要调用

// 结果集结点：只保存指向原链表结点的指针，不复制记录内容
struct SearchHit {
    RecordNode* record;
    SearchHit* next;
    explicit SearchHit(RecordNode* node) : record(node), next(nullptr) {}
};

// 结果集链表：头指针、尾指针、命中条数（与 RecordList 的写法一致）
struct SearchResult {
    SearchHit* head;
    SearchHit* tail;
    int count;
    SearchResult() : head(nullptr), tail(nullptr), count(0) {}
    ~SearchResult() { clearSearchResult(*this); }
    SearchResult(const SearchResult&) = delete;
    SearchResult& operator=(const SearchResult&) = delete;
};

// ==================== 结果集操作 ====================

// 释放结果集的全部结点。注意：只 delete 结果结点，不 delete RecordNode，
// 记录结点归 RecordList 所有，由 RecordList 的析构函数负责释放。
void clearSearchResult(SearchResult& result) {
    SearchHit* cur = result.head;
    while (cur != nullptr) {
        SearchHit* next = cur->next;
        delete cur;
        cur = next;
    }
    result.head = nullptr;
    result.tail = nullptr;
    result.count = 0;
}

// 尾插一个命中结点（内部函数，供 searchByName 使用）
static void appendHit(SearchResult& result, RecordNode* node) {
    SearchHit* hit = new SearchHit(node);
    if (result.tail != nullptr) {
        result.tail->next = hit;
    } else {
        result.head = hit;
    }
    result.tail = hit;
    ++result.count;
}

// ==================== 姓名匹配与搜索 ====================

// 姓名模糊匹配：name 中包含 keyword 即命中。
// 空关键字不算命中；逐字符比较，不依赖库函数，便于在报告中说明算法。
bool nameContains(const std::string& name, const std::string& keyword) {
    if (keyword.empty() || keyword.size() > name.size()) {
        return false;
    }
    for (std::size_t i = 0; i + keyword.size() <= name.size(); ++i) {
        std::size_t j = 0;
        while (j < keyword.size() && name[i + j] == keyword[j]) {
            ++j;
        }
        if (j == keyword.size()) {
            return true;
        }
    }
    return false;
}

// 按姓名搜索：顺序遍历 RecordList，把姓名包含 keyword 的记录指针加入结果集。
// 先清空 result；返回值与 result.count 相同（命中条数）。
// 同一个人有多条进出记录时，每条命中的记录都会被列出。
int searchByName(RecordList& records, const std::string& keyword, SearchResult& result) {
    clearSearchResult(result);
    for (RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        if (nameContains(cur->data.name, keyword)) {
            appendHit(result, cur);
        }
    }
    return result.count;
}

// ==================== 学号匹配与搜索 ====================

// 按学号查找：学号是学生的唯一标识，做精确匹配（区别于姓名的模糊匹配）。
// 同一名学生会有一进一出等多条记录，全部按文件顺序收进结果集；返回命中条数。
int searchByStudentId(RecordList& records, const std::string& studentId, SearchResult& result) {
    clearSearchResult(result);
    for (RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        if (cur->data.studentId == studentId) {
            appendHit(result, cur);
        }
    }
    return result.count;
}

// 取该生最近一次记录：time 是 "YYYY-MM-DD HH:MM" 格式，字符串字典序就是时间顺序，
// 逐条比较取最大；时间相同时取链表中靠后的那条。假定 result 非空。
const Record* latestRecordOf(const SearchResult& result) {
    const Record* latest = &result.head->record->data;
    for (SearchHit* hit = result.head; hit != nullptr; hit = hit->next) {
        if (hit->record->data.time >= latest->time) {
            latest = &hit->record->data;
        }
    }
    return latest;
}

// ==================== 上一次查询结果（模块内保存） ====================
// 供“按学号排序 / 查看上一次 / 导出”使用：最近一次查询的结果集留在这里，
// 下一次执行查询时被清空重建。它仍然只是指向 RecordList 结点的指针。
static SearchResult g_lastResult;
static bool g_hasLastResult = false;      // 是否执行过查询
static std::string g_lastQueryDesc;       // 本次查询条件的文字说明

static void rememberQuery(const std::string& desc) {
    g_hasLastResult = true;
    g_lastQueryDesc = desc;
}

// ==================== 多条件筛选（学号前缀 / 宿舍 / 性别 / 日期范围） ====================

// 筛选条件：空字符串表示该条件不限
struct SearchFilter {
    std::string idPrefix;   // 学号前缀
    std::string building;   // 寝室楼，如 7栋
    std::string room;       // 寝室号，如 209
    std::string gender;     // 男 / 女
    std::string beginDate;  // yyyy-mm-dd（含）
    std::string endDate;    // yyyy-mm-dd（含）
};

// 学号是否以 prefix 开头
bool idStartsWith(const std::string& id, const std::string& prefix) {
    if (prefix.size() > id.size()) {
        return false;
    }
    return id.compare(0, prefix.size(), prefix) == 0;
}

// 判断一条记录是否满足全部非空条件
bool matchFilter(const Record& rec, const SearchFilter& f) {
    if (!f.idPrefix.empty() && !idStartsWith(rec.studentId, f.idPrefix)) {
        return false;
    }
    if (!f.building.empty() && rec.building != f.building) {
        return false;
    }
    if (!f.room.empty() && rec.room != f.room) {
        return false;
    }
    if (!f.gender.empty() && rec.gender != f.gender) {
        return false;
    }
    if (!f.beginDate.empty() || !f.endDate.empty()) {
        std::string date = rec.time.substr(0, 10);   // time 是 yyyy-mm-dd HH:MM
        if (!f.beginDate.empty() && date < f.beginDate) {
            return false;
        }
        if (!f.endDate.empty() && date > f.endDate) {
            return false;
        }
    }
    return true;
}

// 按条件筛选：顺序遍历 RecordList，把满足条件的记录指针加入结果集；返回命中条数。
int searchByFilter(RecordList& records, const SearchFilter& filter, SearchResult& result) {
    clearSearchResult(result);
    for (RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        if (matchFilter(cur->data, filter)) {
            appendHit(result, cur);
        }
    }
    return result.count;
}

// 取每名学生的最后一条记录（按 time 比较取最大，时间相同取链表中靠后的），存入 result。
// 结果按学生第一次出现的顺序排列；结果集结点仍只存指针，不复制记录。
void collectLatestPerStudent(RecordList& records, SearchResult& result) {
    clearSearchResult(result);
    for (RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        SearchHit* found = nullptr;
        for (SearchHit* hit = result.head; hit != nullptr; hit = hit->next) {
            if (hit->record->data.studentId == cur->data.studentId) {
                found = hit;
                break;
            }
        }
        if (found == nullptr) {
            appendHit(result, cur);
        } else if (cur->data.time >= found->record->data.time) {
            found->record = cur;   // 找到更晚的一条，替换指针
        }
    }
}

// ==================== 结果输出（分页） ====================

// 打印表头（与 printRecordRow 的列宽一一对应）
void printSearchHeader() {
    std::cout << padRight("序号", 4) << ' '
              << padRight("记录编号", 8) << ' '
              << padRight("学号", 8) << ' '
              << padRight("姓名", 8) << ' '
              << padRight("性别", 4) << ' '
              << padRight("学院", 10) << ' '
              << padRight("寝室楼", 6) << ' '
              << padRight("寝室号", 6) << ' '
              << padRight("类型", 4) << ' '
              << padRight("时间", 17) << ' '
              << padRight("事由", 10) << ' '
              << "值班人" << '\n';
    std::cout << std::string(120, '-') << '\n';
}

// 打印一条命中记录
void printRecordRow(int index, const Record& rec) {
    std::cout << padRight(std::to_string(index), 4) << ' '
              << padRight(rec.recordId, 8) << ' '
              << padRight(rec.studentId, 8) << ' '
              << padRight(rec.name, 8) << ' '
              << padRight(rec.gender, 4) << ' '
              << padRight(rec.college, 10) << ' '
              << padRight(rec.building, 6) << ' '
              << padRight(rec.room, 6) << ' '
              << padRight(rec.type, 4) << ' '
              << padRight(rec.time, 17) << ' '
              << padRight(rec.reason.empty() ? std::string("-") : rec.reason, 10) << ' '
              << rec.dutyPerson << '\n';
}

// 分页显示结果集：每页 10 条，回车看下一页，输入 q 结束查看。
// 结果集只保存指针，这里不改动原 RecordList。
void printSearchResult(const SearchResult& result) {
    const int kPageSize = 10;
    if (result.count == 0) {
        return;
    }

    const int pageCount = (result.count + kPageSize - 1) / kPageSize;
    int page = 1;
    int shownTotal = 0;
    SearchHit* cur = result.head;

    while (cur != nullptr) {
        if (pageCount > 1) {
            std::cout << "\n----- 第 " << page << " / " << pageCount << " 页 -----\n";
        }
        printSearchHeader();

        int shown = 0;
        while (cur != nullptr && shown < kPageSize) {
            printRecordRow(shownTotal + 1, cur->record->data);
            cur = cur->next;
            ++shown;
            ++shownTotal;
        }

        if (cur == nullptr) {
            break;
        }

        std::cout << "回车继续下一页，输入 q 结束查看：";
        std::string cmd;
        if (!std::getline(std::cin, cmd)) {
            break;   // 输入结束（EOF）
        }
        if (cmd == "q" || cmd == "Q") {
            std::cout << "已结束查看，还有 " << (result.count - shownTotal) << " 条未显示。\n";
            break;
        }
        ++page;
    }
}

// ==================== 结果集排序 / 导出 ====================

// 对结果集按学号升序做链表插入排序：只调整结果结点的 next 指针，
// 不改动原 RecordList 的顺序，也不复制记录数据。相同学号保持原有先后。
void sortHitsByStudentId(SearchResult& result) {
    SearchHit* sorted = nullptr;
    SearchHit* cur = result.head;
    while (cur != nullptr) {
        SearchHit* next = cur->next;          // 先记住原链表的后续结点
        SearchHit* prev = nullptr;
        SearchHit* pos = sorted;
        while (pos != nullptr && pos->record->data.studentId <= cur->record->data.studentId) {
            prev = pos;
            pos = pos->next;
        }
        cur->next = pos;
        if (prev == nullptr) {
            sorted = cur;
        } else {
            prev->next = cur;
        }
        cur = next;
    }

    result.head = sorted;
    result.tail = nullptr;
    if (sorted != nullptr) {
        SearchHit* t = sorted;
        while (t->next != nullptr) {
            t = t->next;
        }
        result.tail = t;
    }
}

// 把结果集导出为文本文件（制表符分隔，UTF-8 带 BOM，Excel / 记事本可直接打开）。
// Windows 下用宽字符文件名打开（中文文件名不会乱码）；无结果或打不开返回 false。
bool exportResult(const SearchResult& result, const std::string& fileName) {
    if (result.count == 0) {
        return false;
    }

    std::ostringstream out;
    out << "\xEF\xBB\xBF";
    out << "记录编号\t学号\t姓名\t性别\t学院\t寝室楼\t寝室号\t进出类型\t时间\t事由\t值班人\n";
    for (SearchHit* hit = result.head; hit != nullptr; hit = hit->next) {
        const Record& r = hit->record->data;
        out << r.recordId << '\t' << r.studentId << '\t' << r.name << '\t' << r.gender << '\t'
            << r.college << '\t' << r.building << '\t' << r.room << '\t' << r.type << '\t'
            << r.time << '\t' << r.reason << '\t' << r.dutyPerson << '\n';
    }
    std::string content = out.str();

#ifdef _WIN32
    std::wstring wide = utf8ToWide(fileName);
    if (wide.empty()) {
        return false;
    }
    std::FILE* fp = _wfopen(wide.c_str(), L"wb");
#else
    std::FILE* fp = std::fopen(fileName.c_str(), "wb");
#endif
    if (fp == nullptr) {
        return false;
    }
    std::size_t written = std::fwrite(content.data(), 1, content.size(), fp);
    std::fclose(fp);
    return written == content.size();
}

// 在寝状态表格（分页）：result 是“每名学生最后一条记录”。
// 最后一条是“进”判为在寝，“出”判为外出。
void printInDormStatus(const SearchResult& latest) {
    const int kPageSize = 10;
    if (latest.count == 0) {
        std::cout << "没有可显示的记录。\n";
        return;
    }

    int cntIn = 0;
    int cntOut = 0;
    for (SearchHit* h = latest.head; h != nullptr; h = h->next) {
        if (h->record->data.type == "进") {
            ++cntIn;
        } else {
            ++cntOut;
        }
    }

    const int pageCount = (latest.count + kPageSize - 1) / kPageSize;
    int page = 1;
    int shownTotal = 0;
    SearchHit* cur = latest.head;

    while (cur != nullptr) {
        if (pageCount > 1) {
            std::cout << "\n----- 第 " << page << " / " << pageCount << " 页 -----\n";
        }
        std::cout << padRight("学号", 8) << ' ' << padRight("姓名", 8) << ' '
                  << padRight("性别", 4) << ' ' << padRight("寝室", 10) << ' '
                  << padRight("状态", 6) << ' ' << "最近一次记录\n";
        std::cout << std::string(70, '-') << '\n';

        int shown = 0;
        while (cur != nullptr && shown < kPageSize) {
            const Record& r = cur->record->data;
            bool inDorm = (r.type == "进");
            std::cout << padRight(r.studentId, 8) << ' ' << padRight(r.name, 8) << ' '
                      << padRight(r.gender, 4) << ' ' << padRight(r.building + " " + r.room, 10) << ' '
                      << padRight(inDorm ? "在寝" : "外出", 6) << ' '
                      << r.type << "  " << r.time << "（" << r.recordId << "）\n";
            cur = cur->next;
            ++shown;
            ++shownTotal;
        }

        if (cur == nullptr) {
            break;
        }

        std::cout << "回车继续下一页，输入 q 结束查看：";
        std::string cmd;
        if (!std::getline(std::cin, cmd)) {
            break;   // 输入结束（EOF）
        }
        if (cmd == "q" || cmd == "Q") {
            std::cout << "已结束查看，还有 " << (latest.count - shownTotal) << " 名学生未显示。\n";
            break;
        }
        ++page;
    }

    std::cout << "\n统计（按有进出记录的学生）：共 " << latest.count << " 人，在寝 "
              << cntIn << " 人，外出 " << cntOut << " 人。\n";
}

// ==================== 查询流程 ====================

// 菜单 1：按姓名搜索
void doSearchByName(RecordList& records) {
    std::cout << "\n---------- 按姓名搜索 ----------\n";
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法搜索。\n";
        return;
    }

    std::cout << "请输入姓名关键字（支持只输入姓或名的一部分，输入 0 返回）：";
    std::string keyword;
    if (!(std::cin >> keyword)) {
        if (std::cin.eof()) {
            return;   // 输入结束
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');   // 读完立即清掉本行剩余的回车
    if (keyword == "0") {
        return;
    }

    searchByName(records, keyword, g_lastResult);
    rememberQuery("姓名包含\"" + keyword + "\"");

    if (g_lastResult.count == 0) {
        std::cout << "未找到姓名包含\"" << keyword << "\"的记录（命中 0 条）。\n";
        return;
    }

    std::cout << "共找到 " << g_lastResult.count << " 条姓名包含\"" << keyword << "\"的记录：\n";
    printSearchResult(g_lastResult);
}

// 菜单 2：按学号查找学生
void doSearchByStudentId(RecordList& records) {
    std::cout << "\n---------- 按学号查找学生 ----------\n";
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法查找。\n";
        return;
    }

    std::cout << "请输入学号（6 位数字，例如 250070；输入 0 返回）：";
    std::string studentId;
    if (!(std::cin >> studentId)) {
        if (std::cin.eof()) {
            return;   // 输入结束
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');   // 读完立即清掉本行剩余的回车
    if (studentId == "0") {
        return;
    }

    searchByStudentId(records, studentId, g_lastResult);
    rememberQuery("学号 " + studentId);

    if (g_lastResult.count == 0) {
        std::cout << "未找到学号为\"" << studentId << "\"的学生（命中 0 条）。\n";
        return;
    }

    // 学生基本信息：同一学号的姓名、性别、学院、寝室等字段在数据中一致，取第一条即可
    const Record& info = g_lastResult.head->record->data;
    std::cout << "\n【学生信息】\n";
    std::cout << "学号：" << info.studentId << "    姓名：" << info.name
              << "    性别：" << info.gender << "\n";
    std::cout << "学院：" << info.college << "    寝室：" << info.building
              << " " << info.room << "\n";

    const Record* latest = latestRecordOf(g_lastResult);
    std::cout << "最近一次记录：" << latest->type << "  " << latest->time
              << "（记录编号 " << latest->recordId << "）\n";

    std::cout << "\n该生共有 " << g_lastResult.count << " 条进出记录：\n";
    printSearchResult(g_lastResult);
}

// 菜单 3：按学号前缀查询
void doSearchByIdPrefix(RecordList& records) {
    std::cout << "\n---------- 按学号前缀查询 ----------\n";
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法查询。\n";
        return;
    }

    std::cout << "请输入学号前缀（例如 25 查 25 级，输入 0 返回）：";
    std::string prefix;
    if (!(std::cin >> prefix)) {
        if (std::cin.eof()) {
            return;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');   // 读完立即清掉本行剩余的回车
    if (prefix == "0") {
        return;
    }
    for (std::size_t i = 0; i < prefix.size(); ++i) {
        if (!std::isalnum(static_cast<unsigned char>(prefix[i]))) {
            std::cout << "学号前缀只能包含字母和数字。\n";
            return;
        }
    }

    SearchFilter filter;
    filter.idPrefix = prefix;
    searchByFilter(records, filter, g_lastResult);
    rememberQuery("学号前缀 " + prefix);

    if (g_lastResult.count == 0) {
        std::cout << "未找到学号以\"" << prefix << "\"开头的记录（命中 0 条）。\n";
        return;
    }
    std::cout << "共找到学号以\"" << prefix << "\"开头的记录 " << g_lastResult.count << " 条：\n";
    printSearchResult(g_lastResult);
}

// 菜单 4：按宿舍号查询（寝室楼 + 寝室号）
void doSearchByDorm(RecordList& records) {
    std::cout << "\n---------- 按宿舍号查询 ----------\n";
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法查询。\n";
        return;
    }

    std::cout << "请输入宿舍号（如 7栋 209 或 7栋209，也可只输寝室号 209；输入 0 返回）：";
    std::string line;
    if (!std::getline(std::cin, line)) {
        return;   // 输入结束
    }
    line = trimCopy(line);
    if (line.empty() || line == "0") {
        return;
    }

    std::string building;
    std::string room;
    splitDormInput(line, building, room);

    SearchFilter filter;
    filter.building = building;
    filter.room = room;
    searchByFilter(records, filter, g_lastResult);
    rememberQuery("宿舍 " + line);

    if (g_lastResult.count == 0) {
        std::cout << "未找到宿舍号\"" << line << "\"的记录（命中 0 条）。\n";
        return;
    }
    std::cout << "共找到宿舍号\"" << line << "\"的记录 " << g_lastResult.count << " 条：\n";
    printSearchResult(g_lastResult);
}

// 菜单 5：按性别查询
void doSearchByGender(RecordList& records) {
    std::cout << "\n---------- 按性别查询 ----------\n";
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法查询。\n";
        return;
    }

    std::cout << "请输入性别（男/女，输入 0 返回）：";
    std::string gender;
    if (!(std::cin >> gender)) {
        if (std::cin.eof()) {
            return;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');   // 读完立即清掉本行剩余的回车
    if (gender == "0") {
        return;
    }
    if (gender != "男" && gender != "女") {
        std::cout << "性别只能输入 男 或 女。\n";
        return;
    }

    SearchFilter filter;
    filter.gender = gender;
    searchByFilter(records, filter, g_lastResult);
    rememberQuery("性别 " + gender);

    if (g_lastResult.count == 0) {
        std::cout << "未找到性别为\"" << gender << "\"的记录（命中 0 条）。\n";
        return;
    }
    std::cout << "共找到性别为\"" << gender << "\"的记录 " << g_lastResult.count << " 条：\n";
    printSearchResult(g_lastResult);
}

// 菜单 6：宿舍 + 性别 组合查询（任一条件输 * 表示不限）
void doSearchByDormAndGender(RecordList& records) {
    std::cout << "\n---------- 宿舍 + 性别 组合查询 ----------\n";
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法查询。\n";
        return;
    }

    std::cout << "请输入宿舍号（如 7栋 209，输入 * 不限，输入 0 返回）：";
    std::string line;
    if (!std::getline(std::cin, line)) {
        return;
    }
    line = trimCopy(line);
    if (line == "0") {
        return;
    }

    std::string building;
    std::string room;
    if (line != "*" && !line.empty()) {
        splitDormInput(line, building, room);
    }

    std::cout << "请输入性别（男/女，输入 * 不限，输入 0 返回）：";
    std::string gender;
    if (!(std::cin >> gender)) {
        if (std::cin.eof()) {
            return;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');   // 读完立即清掉本行剩余的回车
    if (gender == "0") {
        return;
    }
    if (gender != "*" && gender != "男" && gender != "女") {
        std::cout << "性别只能输入 男、女 或 *。\n";
        return;
    }
    if (gender == "*") {
        gender.clear();
    }

    SearchFilter filter;
    filter.building = building;
    filter.room = room;
    filter.gender = gender;
    searchByFilter(records, filter, g_lastResult);
    rememberQuery("宿舍 " + line + " + 性别 " + (gender.empty() ? std::string("*") : gender));

    if (g_lastResult.count == 0) {
        std::cout << "未找到符合条件的学生记录（命中 0 条）。\n";
        return;
    }
    std::cout << "共找到符合条件的记录 " << g_lastResult.count << " 条：\n";
    printSearchResult(g_lastResult);
}

// 菜单 7：按日期范围查询（闭区间，含起止日）
void doSearchByDateRange(RecordList& records) {
    std::cout << "\n---------- 按日期范围查询 ----------\n";
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法查询。\n";
        return;
    }

    std::string beginDate;
    std::string endDate;
    std::cout << "请输入起始日期（yyyy-mm-dd，输入 0 返回）：";
    if (!(std::cin >> beginDate)) {
        if (std::cin.eof()) {
            return;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');   // 读完立即清掉本行剩余的回车
    if (beginDate == "0") {
        return;
    }
    if (!isValidDate(beginDate)) {
        std::cout << "日期格式不正确，应为 yyyy-mm-dd。\n";
        return;
    }

    std::cout << "请输入结束日期（yyyy-mm-dd）：";
    if (!(std::cin >> endDate)) {
        if (std::cin.eof()) {
            return;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');   // 清掉本行剩余的回车
    if (!isValidDate(endDate)) {
        std::cout << "日期格式不正确，应为 yyyy-mm-dd。\n";
        return;
    }
    if (endDate < beginDate) {
        std::cout << "结束日期不能早于起始日期。\n";
        return;
    }

    SearchFilter filter;
    filter.beginDate = beginDate;
    filter.endDate = endDate;
    searchByFilter(records, filter, g_lastResult);
    rememberQuery("日期 " + beginDate + " 至 " + endDate);

    if (g_lastResult.count == 0) {
        std::cout << "未找到 " << beginDate << " 至 " << endDate << " 之间的进出记录（命中 0 条）。\n";
        return;
    }
    std::cout << "共找到 " << beginDate << " 至 " << endDate << " 之间的进出记录 "
              << g_lastResult.count << " 条：\n";
    printSearchResult(g_lastResult);
}

// 菜单 8：在寝状态查询（每名学生的最后一条记录：进=在寝，出=外出）
void doQueryInDormStatus(RecordList& records) {
    std::cout << "\n---------- 在寝状态查询 ----------\n";
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法查询。\n";
        return;
    }

    SearchResult latest;
    collectLatestPerStudent(records, latest);
    std::cout << "每名学生取最后一条记录判断状态：最后一条是\"进\"为在寝，\"出\"为外出。\n";
    printInDormStatus(latest);
}

// 菜单 9：按学号排序上一次查询结果
void doSortLastResult() {
    if (!g_hasLastResult) {
        std::cout << "还没有查询结果，请先执行 1~7 的查询。\n";
        return;
    }
    if (g_lastResult.count == 0) {
        std::cout << "上一次查询没有命中记录，没有可排序的结果。\n";
        return;
    }

    sortHitsByStudentId(g_lastResult);
    std::cout << "已按学号升序排序上一次查询结果（共 " << g_lastResult.count
              << " 条），之后的查看和导出都按这个顺序：\n";
    printSearchResult(g_lastResult);
}

// 菜单 10：查看上一次查询结果
void doShowLastResult() {
    if (!g_hasLastResult) {
        std::cout << "还没有查询结果，请先执行 1~7 的查询。\n";
        return;
    }
    if (g_lastResult.count == 0) {
        std::cout << "上一次查询（" << g_lastQueryDesc << "）没有命中记录。\n";
        return;
    }
    std::cout << "\n上一次查询：" << g_lastQueryDesc << "，共 " << g_lastResult.count << " 条记录：\n";
    printSearchResult(g_lastResult);
}

// 菜单 11：导出上一次查询结果
void doExportLastResult() {
    if (!g_hasLastResult) {
        std::cout << "还没有查询结果，请先执行 1~7 的查询。\n";
        return;
    }
    if (g_lastResult.count == 0) {
        std::cout << "上一次查询没有命中记录，没有可导出的结果。\n";
        return;
    }

    std::cout << "请输入导出文件名（直接回车使用 query_result.txt）：";
    std::string fileName;
    if (!std::getline(std::cin, fileName)) {
        return;
    }
    fileName = trimCopy(fileName);
    if (fileName.empty()) {
        fileName = "query_result.txt";
    }

    if (fileExists(fileName)) {
        std::cout << "文件 " << fileName << " 已存在，确认覆盖吗（y/n）：";
        std::string answer;
        if (!std::getline(std::cin, answer)) {
            return;
        }
        if (answer != "y" && answer != "Y") {
            std::cout << "已取消导出。\n";
            return;
        }
    }

    if (exportResult(g_lastResult, fileName)) {
        std::cout << "导出成功：共 " << g_lastResult.count << " 条，已写入 " << fileName << "。\n";
    } else {
        std::cout << "导出失败，请检查目录是否存在以及是否有写入权限。\n";
    }
}

// 菜单 12：按宿舍统计（人数、在寝、外出）
void doStatsByDorm(RecordList& records) {
    std::cout << "\n---------- 按宿舍统计 ----------\n";
    if (records.count == 0) {
        std::cout << "当前没有进出记录，无法统计。\n";
        return;
    }

    // 先取每名学生的最后一条记录：一人一条，用它判断在寝 / 外出
    SearchResult latest;
    collectLatestPerStudent(records, latest);

    std::cout << padRight("宿舍", 10) << ' ' << padRight("人数", 6) << ' '
              << padRight("在寝", 6) << ' ' << "外出\n";
    std::cout << std::string(42, '-') << '\n';

    int dormCount = 0;
    int totalIn = 0;
    int totalOut = 0;

    for (SearchHit* h = latest.head; h != nullptr; h = h->next) {
        const Record& curRec = h->record->data;
        bool seen = false;
        for (SearchHit* q = latest.head; q != h; q = q->next) {
            if (q->record->data.building == curRec.building && q->record->data.room == curRec.room) {
                seen = true;
                break;
            }
        }
        if (seen) {
            continue;   // 这个宿舍已经统计过
        }

        int cnt = 0;
        int in = 0;
        int out = 0;
        for (SearchHit* q = latest.head; q != nullptr; q = q->next) {
            if (q->record->data.building == curRec.building && q->record->data.room == curRec.room) {
                ++cnt;
                if (q->record->data.type == "进") {
                    ++in;
                } else {
                    ++out;
                }
            }
        }

        std::cout << padRight(curRec.building + " " + curRec.room, 10) << ' '
                  << padRight(std::to_string(cnt), 6) << ' '
                  << padRight(std::to_string(in), 6) << ' ' << out << '\n';
        ++dormCount;
        totalIn += in;
        totalOut += out;
    }

    std::cout << std::string(42, '-') << '\n';
    std::cout << "共 " << dormCount << " 个宿舍、" << latest.count << " 名学生：在寝 "
              << totalIn << " 人，外出 " << totalOut << " 人。\n";
    std::cout << "注：只统计有进出记录的学生；数据中没有单独的学生名册，不存在\"无记录\"学生。\n";
}

// ==================== 模块菜单 ====================

// 数据搜索模块菜单：供主程序调用，也可由本文件自带的 main 直接调用。
void dataSearchMenu(RecordList& records) {
    while (true) {
        std::cout << "\n---------- 数据查询 ----------\n";
        std::cout << "--- 学生信息查询 ---\n";
        std::cout << "1. 按姓名搜索（模糊）\n";
        std::cout << "2. 按学号查找学生（精确）\n";
        std::cout << "3. 按学号前缀查询\n";
        std::cout << "4. 按宿舍号查询\n";
        std::cout << "5. 按性别查询\n";
        std::cout << "6. 宿舍 + 性别 组合查询\n";
        std::cout << "--- 进出记录查询 ---\n";
        std::cout << "7. 按日期范围查询\n";
        std::cout << "8. 在寝状态查询\n";
        std::cout << "--- 结果集 ---\n";
        std::cout << "9. 按学号排序上一次查询结果\n";
        std::cout << "10. 查看上一次查询结果\n";
        std::cout << "11. 导出上一次查询结果\n";
        std::cout << "--- 统计 ---\n";
        std::cout << "12. 按宿舍统计\n";
        std::cout << "0. 返回主菜单\n";
        std::cout << "请选择：";
        std::string line;
        if (!std::getline(std::cin, line)) {
            return;   // 输入结束（例如重定向的输入用完了）
        }
        std::istringstream iss(line);
        int choice = 0;
        char extra = 0;
        if (!(iss >> choice) || (iss >> extra)) {
            std::cout << "输入有误，请输入数字。\n";
            continue;
        }

        if (choice == 0) {
            return;
        } else if (choice == 1) {
            doSearchByName(records);
        } else if (choice == 2) {
            doSearchByStudentId(records);
        } else if (choice == 3) {
            doSearchByIdPrefix(records);
        } else if (choice == 4) {
            doSearchByDorm(records);
        } else if (choice == 5) {
            doSearchByGender(records);
        } else if (choice == 6) {
            doSearchByDormAndGender(records);
        } else if (choice == 7) {
            doSearchByDateRange(records);
        } else if (choice == 8) {
            doQueryInDormStatus(records);
        } else if (choice == 9) {
            doSortLastResult();
        } else if (choice == 10) {
            doShowLastResult();
        } else if (choice == 11) {
            doExportLastResult();
        } else if (choice == 12) {
            doStatsByDorm(records);
        } else {
            std::cout << "没有这个选项，请重新选择。\n";
        }
    }
}

// ==================== 模块自测入口 ====================
// 编译进主程序时用 -DDAM_SEARCH_NO_MAIN 屏蔽这个 main
#ifndef DAM_SEARCH_NO_MAIN
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);   // 控制台用 UTF-8 显示中文
#endif

    std::string path = (argc > 1) ? std::string(argv[1]) : std::string("data/records.csv");

    RecordList records;
    int okRows = 0;
    int badRows = 0;
    if (!loadFromFile(path, records, okRows, badRows)) {
        std::cout << "加载数据文件失败：" << path << "\n"
                  << "请在仓库根目录运行，或把数据文件路径作为参数传入。\n";
        return 1;
    }
    std::cout << "已加载进出记录 " << records.count << " 条（成功 " << okRows
              << " 行，跳过 " << badRows << " 行）。\n";

    dataSearchMenu(records);

    std::cout << "数据查询已退出。\n";
    return 0;
}
#endif
