// ============================================================
//  D-A-M-system 数据搜索模块（M2 阶段：按姓名查找 + 按学号查找学生）
//
//  依据 M1《数据查询功能模块图》实现其中"按姓名查询"和"按学号查询"两条：
//    * 姓名模糊匹配：姓名中包含输入的关键字即命中
//    * 按学号查找学生：学号精确匹配，列出该生基本信息、全部进出记录和最近一次记录
//    * 查询结果用结果集链表保存，只存指向原链表结点的指针，不复制记录
//    * 命中条数提示；0 条时提示"未找到…"
//    * 结果分页显示：每页 10 条，回车翻页，输入 q 结束查看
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

#include <iostream>
#include <limits>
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
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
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
    if (keyword == "0") {
        return;
    }

    SearchResult result;
    searchByName(records, keyword, result);

    if (result.count == 0) {
        std::cout << "未找到姓名包含\"" << keyword << "\"的记录（命中 0 条）。\n";
        return;
    }

    std::cout << "共找到 " << result.count << " 条姓名包含\"" << keyword << "\"的记录：\n";
    printSearchResult(result);
    // result 析构时自动释放结果集结点，原记录链表不受影响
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
    if (studentId == "0") {
        return;
    }

    SearchResult result;
    searchByStudentId(records, studentId, result);

    if (result.count == 0) {
        std::cout << "未找到学号为\"" << studentId << "\"的学生（命中 0 条）。\n";
        return;
    }

    // 学生基本信息：同一学号的姓名、性别、学院、寝室等字段在数据中一致，取第一条即可
    const Record& info = result.head->record->data;
    std::cout << "\n【学生信息】\n";
    std::cout << "学号：" << info.studentId << "    姓名：" << info.name
              << "    性别：" << info.gender << "\n";
    std::cout << "学院：" << info.college << "    寝室：" << info.building
              << " " << info.room << "\n";

    const Record* latest = latestRecordOf(result);
    std::cout << "最近一次记录：" << latest->type << "  " << latest->time
              << "（记录编号 " << latest->recordId << "）\n";

    std::cout << "\n该生共有 " << result.count << " 条进出记录：\n";
    printSearchResult(result);
}

// ==================== 模块菜单 ====================

// 数据搜索模块菜单：供主程序调用，也可由本文件自带的 main 直接调用。
void dataSearchMenu(RecordList& records) {
    int choice;
    while (true) {
        std::cout << "\n===== 数据搜索模块 =====\n";
        std::cout << "1. 按姓名搜索\n";
        std::cout << "2. 按学号查找学生\n";
        std::cout << "0. 返回上级菜单\n";
        std::cout << "请输入选择：";
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) {
                return;   // 输入结束（例如重定向的输入用完了）
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "输入有误，请输入数字！\n";
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice == 0) {
            return;
        } else if (choice == 1) {
            doSearchByName(records);
        } else if (choice == 2) {
            doSearchByStudentId(records);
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

    std::cout << "数据搜索模块已退出。\n";
    return 0;
}
#endif
