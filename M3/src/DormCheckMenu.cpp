#include "DormCheckMenu.h"

#include "DormCheck.h"

#include <iostream>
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

std::string lastRecordText(const DormCheckEntry& entry) {
    if (entry.lastTime.empty()) {
        return "无";
    }
    return entry.lastTime + " " + entry.lastType;
}

void showByStatus(const std::vector<DormCheckEntry>& entries, const std::string& status,
                  const std::string& title) {
    std::vector<const DormCheckEntry*> list;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].status == status) {
            list.push_back(&entries[i]);
        }
    }

    if (list.empty()) {
        std::cout << title << "：无\n";
        return;
    }

    std::cout << "\n" << title << "（共 " << list.size() << " 人）\n";
    std::cout << "寝室 | 学号 | 姓名 | 最后记录\n";
    for (std::size_t i = 0; i < list.size(); ++i) {
        const DormCheckEntry& entry = *list[i];
        std::cout << entry.building << " " << entry.room << " | " << entry.studentId << " | "
                  << entry.name << " | " << lastRecordText(entry) << "\n";
        if ((i + 1) % kPageSize == 0 && i + 1 < list.size()) {
            if (!pageBreak()) {
                return;
            }
        }
    }
}

void showAllEntries(const std::vector<DormCheckEntry>& entries) {
    if (entries.empty()) {
        std::cout << "没有查寝明细。\n";
        return;
    }

    std::cout << "\n全部查寝明细（共 " << entries.size() << " 人）\n";
    std::cout << "学号 | 姓名 | 性别 | 学院 | 寝室楼 | 寝室号 | 状态 | 最后记录时间 | 最后记录类型\n";
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const DormCheckEntry& entry = entries[i];
        std::cout << entry.studentId << " | " << entry.name << " | " << entry.gender << " | "
                  << entry.college << " | " << entry.building << " | " << entry.room << " | "
                  << entry.status << " | "
                  << (entry.lastTime.empty() ? "-" : entry.lastTime) << " | "
                  << (entry.lastType.empty() ? "-" : entry.lastType) << "\n";
        if ((i + 1) % kPageSize == 0 && i + 1 < entries.size()) {
            if (!pageBreak()) {
                return;
            }
        }
    }
}

} // namespace

void dormCheckMenu(const RecordList& records) {
    std::cout << "\n---------- 查寝点名 ----------\n";
    std::cout << "请输入查寝时间（YYYY-MM-DD HH:MM，回车返回）：";
    std::string checkTime;
    if (!std::getline(std::cin, checkTime)) {
        std::cout << "\n输入结束。\n";
        return;
    }
    checkTime = trim(checkTime);
    if (checkTime.empty()) {
        std::cout << "已返回主菜单。\n";
        return;
    }
    if (!isValidCheckTime(checkTime)) {
        std::cout << "时间格式不正确，应为 YYYY-MM-DD HH:MM，且日期要真实存在。\n";
        return;
    }

    std::vector<DormCheckEntry> entries;
    DormCheckSummary summary;
    runDormCheck(records, checkTime, entries);
    summarizeDormCheck(entries, summary);

    std::cout << "\n---------- 查寝结果 ----------\n";
    std::cout << "查寝时间：" << checkTime << "\n";
    std::cout << "学生总数 " << summary.total << "，在寝 " << summary.inDorm
              << "，外出 " << summary.outDorm << "，无记录 " << summary.noRecord << "\n";
    std::cout << "说明：无记录只表示该时间点前没有进出记录，不等同于当时不在校。\n";

    while (true) {
        std::cout << "\n  查寝时间：" << checkTime << "\n";
        std::cout << "  1. 在寝名单（" << summary.inDorm << " 人）\n";
        std::cout << "  2. 外出名单（" << summary.outDorm << " 人）\n";
        std::cout << "  3. 无记录名单（" << summary.noRecord << " 人）\n";
        std::cout << "  4. 全部明细（" << summary.total << " 人）\n";
        std::cout << "  5. 导出结果\n";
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
            std::cout << "已返回主菜单。\n";
            return;
        } else if (choice == 1) {
            showByStatus(entries, "在寝", "在寝名单");
        } else if (choice == 2) {
            showByStatus(entries, "外出", "外出名单");
        } else if (choice == 3) {
            showByStatus(entries, "无记录", "无记录名单");
        } else if (choice == 4) {
            showAllEntries(entries);
        } else if (choice == 5) {
            std::cout << "导出路径（回车默认 dorm_check_result.txt）：";
            std::string path;
            if (!std::getline(std::cin, path)) {
                std::cout << "\n输入结束，已取消导出。\n";
                return;
            }
            path = trim(path);
            if (path.empty()) {
                path = "dorm_check_result.txt";
            }
            std::string message;
            exportDormCheck(path, entries, checkTime, summary, message);
            std::cout << message << "\n";
        } else {
            std::cout << "没有这个选项，请重新选择。\n";
        }
    }
}
