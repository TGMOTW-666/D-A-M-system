#include "MainMenu.h"

#include "DataSearch.h"
#include "DormCheckMenu.h"
#include "RecordMenu.h"
#include "SortStats.h"
#include "Warning.h"

#include <iostream>
#include <sstream>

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

// 读取菜单编号：输入结束返回 kInputEnd，输入不合法返回 kInputError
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

void showMainMenu(const RecordList& records, const std::string& dataPath, bool modified) {
    std::cout << "\n========== 宿舍进出信息管理系统 ==========\n";
    std::cout << "数据文件：" << dataPath << "\n";
    std::cout << "记录数：" << records.count << " 条    状态："
              << (modified ? "有未保存修改" : "无未保存修改") << "\n";
    std::cout << "------------------------------------------\n";
    std::cout << "  1. 数据查询（多条件、在寝状态、排序、导出、统计）\n";
    std::cout << "  2. 记录管理（登记、修改、删除、查看全部）\n";
    std::cout << "  3. 保存\n";
    std::cout << "  4. 另存为\n";
    std::cout << "  5. 特色功能（配对校验、晚归/未归预警）\n";
    std::cout << "  6. 排序与统计（排序、进出人次、在寝时长）\n";
    std::cout << "  7. 查寝点名（按时间查看在寝情况）\n";
    std::cout << "  0. 退出（有修改时自动保存）\n";
    std::cout << "请选择：";
}

bool autoSaveOnExit(const RecordList& records, const std::string& dataPath, bool& modified) {
    if (!modified) {
        return true;
    }
    if (!saveToFile(dataPath, records)) {
        std::cout << "自动保存失败：" << dataPath << "\n";
        return false;
    }
    modified = false;
    std::cout << "已自动保存：" << dataPath << "\n";
    return true;
}

} // namespace

void mainMenu(RecordList& records, std::string& dataPath, bool& modified) {
    while (true) {
        showMainMenu(records, dataPath, modified);
        int choice = readChoice();

        if (choice == kInputEnd) {
            autoSaveOnExit(records, dataPath, modified);
            std::cout << "输入结束，程序退出。\n";
            return;
        }
        if (choice == kInputError) {
            continue;
        }

        if (choice == 0) {
            if (autoSaveOnExit(records, dataPath, modified)) {
                std::cout << "已退出系统。\n";
                return;
            }
            std::cout << "请先用“另存为”保存数据，再退出。\n";
        } else if (choice == 1) {
            dataSearchMenu(records);
        } else if (choice == 2) {
            recordManageMenu(records, modified);
        } else if (choice == 3) {
            if (saveToFile(dataPath, records)) {
                modified = false;
                std::cout << "保存成功：" << dataPath << "\n";
            } else {
                std::cout << "保存失败：" << dataPath << "\n";
                std::cout << "请检查目录是否存在以及是否有写入权限。\n";
            }
        } else if (choice == 4) {
            std::string newPath;
            std::cout << "请输入另存为路径（回车取消）：";
            if (!std::getline(std::cin, newPath)) {
                std::cout << "\n输入结束，已取消另存为。\n";
                continue;
            }
            newPath = trim(newPath);
            if (newPath.empty()) {
                std::cout << "已取消另存为。\n";
                continue;
            }
            if (saveToFile(newPath, records)) {
                dataPath = newPath;
                modified = false;
                std::cout << "保存成功，当前数据文件：" << dataPath << "\n";
            } else {
                std::cout << "另存为失败：" << newPath << "\n";
            }
        } else if (choice == 5) {
            featureMenu(records);
        } else if (choice == 6) {
            sortStatsMenu(records, modified);
        } else if (choice == 7) {
            dormCheckMenu(records);
        } else {
            std::cout << "没有这个选项，请重新选择。\n";
        }
    }
}
