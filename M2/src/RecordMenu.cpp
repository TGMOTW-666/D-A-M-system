#include "RecordMenu.h"

#include "Warning.h"

#include <iostream>
#include <sstream>
#include <string>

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

void printRecordLine(const Record& r) {
    std::cout << r.recordId << " | " << r.studentId << " | " << r.name << " | "
              << r.gender << " | " << r.college << " | " << r.building << " | "
              << r.room << " | " << r.type << " | " << r.time << " | "
              << r.reason << " | " << r.dutyPerson << "\n";
}

void printRecordTableHeader() {
    std::cout << "记录编号 | 学号 | 姓名 | 性别 | 学院 | 寝室楼 | 寝室号 | "
                 "进出类型 | 时间 | 事由 | 值班人\n";
}

// 读取一行并去掉首尾空白；输入结束时返回 false
bool readLine(const std::string& prompt, std::string& value) {
    std::cout << prompt;
    if (!std::getline(std::cin, value)) {
        return false;
    }
    value = trim(value);
    return true;
}

// 修改记录时读取新值，空输入表示保留原值；allowClear 为 true 时输入 - 可清空
bool readKeepField(const std::string& label, std::string& value, bool allowClear = false) {
    std::string display = value.empty() ? "空" : value;
    std::cout << label << "（当前：" << display;
    if (allowClear) {
        std::cout << "，回车保留，输入 - 清空";
    } else {
        std::cout << "，回车保留";
    }
    std::cout << "）：";
    std::string input;
    if (!std::getline(std::cin, input)) {
        std::cout << "\n输入结束，已取消操作。\n";
        return false;
    }
    input = trim(input);
    if (allowClear && input == "-") {
        value.clear();
    } else if (!input.empty()) {
        value = input;
    }
    return true;
}

bool registerRecord(RecordList& records) {
    Record rec;
    if (!readLine("记录编号（留空自动生成）：", rec.recordId)) {
        std::cout << "\n输入结束，已取消登记。\n";
        return false;
    }
    if (rec.recordId.empty()) {
        rec.recordId = nextRecordId(records);
    }
    if (!readLine("学号：", rec.studentId) ||
        !readLine("姓名：", rec.name) ||
        !readLine("性别（男/女）：", rec.gender) ||
        !readLine("学院：", rec.college) ||
        !readLine("寝室楼：", rec.building) ||
        !readLine("寝室号：", rec.room) ||
        !readLine("进出类型（进/出）：", rec.type) ||
        !readLine("时间（YYYY-MM-DD HH:MM）：", rec.time) ||
        !readLine("事由（可留空）：", rec.reason) ||
        !readLine("值班人：", rec.dutyPerson)) {
        std::cout << "\n输入结束，已取消登记。\n";
        return false;
    }

    std::string message;
    if (!validateRecord(rec, message)) {
        std::cout << "登记失败：" << message << "\n";
        return false;
    }

    // 特色功能一：该生相邻记录连续同类型时提示疑似漏登记，再让管理员决定是否登记
    std::string pairingMessage;
    if (checkPairingBeforeRegister(records, rec, pairingMessage)) {
        std::cout << "警告：" << pairingMessage << "\n";
        std::string confirm;
        if (!readLine("仍要登记吗？(y/N)：", confirm)) {
            std::cout << "\n输入结束，已取消登记。\n";
            return false;
        }
        if (confirm != "y" && confirm != "Y") {
            std::cout << "已取消登记。\n";
            return false;
        }
    }

    if (!addRecord(records, rec)) {
        std::cout << "登记失败：记录编号已存在。\n";
        return false;
    }
    std::cout << "登记成功，记录编号：" << rec.recordId << "\n";
    return true;
}

bool editRecord(RecordList& records) {
    std::string recordId;
    if (!readLine("请输入要修改的记录编号（回车取消）：", recordId)) {
        std::cout << "\n输入结束，已取消修改。\n";
        return false;
    }
    if (recordId.empty()) {
        std::cout << "已取消修改。\n";
        return false;
    }

    Record* found = findRecord(records, recordId);
    if (found == nullptr) {
        std::cout << "没有找到编号为 " << recordId << " 的记录。\n";
        return false;
    }

    Record updated = *found;
    if (!readKeepField("学号", updated.studentId) ||
        !readKeepField("姓名", updated.name) ||
        !readKeepField("性别", updated.gender) ||
        !readKeepField("学院", updated.college) ||
        !readKeepField("寝室楼", updated.building) ||
        !readKeepField("寝室号", updated.room) ||
        !readKeepField("进出类型", updated.type) ||
        !readKeepField("时间", updated.time) ||
        !readKeepField("事由", updated.reason, true) ||
        !readKeepField("值班人", updated.dutyPerson)) {
        return false;
    }

    std::string message;
    if (!validateRecord(updated, message)) {
        std::cout << "修改失败：" << message << "\n";
        return false;
    }
    if (!modifyRecord(records, recordId, updated)) {
        std::cout << "修改失败：记录不存在。\n";
        return false;
    }
    std::cout << "修改成功：" << recordId << "\n";
    return true;
}

bool deleteRecord(RecordList& records) {
    std::string recordId;
    if (!readLine("请输入要删除的记录编号（回车取消）：", recordId)) {
        std::cout << "\n输入结束，已取消删除。\n";
        return false;
    }
    if (recordId.empty()) {
        std::cout << "已取消删除。\n";
        return false;
    }

    Record* found = findRecord(records, recordId);
    if (found == nullptr) {
        std::cout << "没有找到编号为 " << recordId << " 的记录。\n";
        return false;
    }
    std::cout << "将删除以下记录：\n";
    printRecordTableHeader();
    printRecordLine(*found);

    std::string confirm;
    if (!readLine("确认删除？(y/N)：", confirm)) {
        std::cout << "\n输入结束，已取消删除。\n";
        return false;
    }
    if (confirm != "y" && confirm != "Y") {
        std::cout << "已取消删除。\n";
        return false;
    }
    if (!removeRecord(records, recordId)) {
        std::cout << "删除失败：记录不存在。\n";
        return false;
    }
    std::cout << "删除成功：" << recordId << "\n";
    return true;
}

void listAllRecords(const RecordList& records) {
    if (records.count == 0) {
        std::cout << "暂无记录。\n";
        return;
    }
    std::cout << "共 " << records.count << " 条记录。\n";
    printRecordTableHeader();
    int shown = 0;
    for (const RecordNode* cur = records.head; cur != nullptr; cur = cur->next) {
        printRecordLine(cur->data);
        ++shown;
        if (shown < records.count && shown % kPageSize == 0) {
            std::string key;
            std::cout << "按回车继续，输入 q 结束查看：";
            if (!std::getline(std::cin, key)) {
                std::cout << "\n";
                return;
            }
            key = trim(key);
            if (key == "q" || key == "Q") {
                return;
            }
        }
    }
}

void showRecordMenu() {
    std::cout << "\n---------- 记录管理 ----------\n";
    std::cout << "  1. 登记记录\n";
    std::cout << "  2. 修改记录\n";
    std::cout << "  3. 删除记录\n";
    std::cout << "  4. 查看全部记录\n";
    std::cout << "  0. 返回主菜单\n";
    std::cout << "请选择：";
}

} // namespace

void recordManageMenu(RecordList& records, bool& modified) {
    while (true) {
        showRecordMenu();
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
            if (registerRecord(records)) {
                modified = true;
            }
        } else if (choice == 2) {
            if (editRecord(records)) {
                modified = true;
            }
        } else if (choice == 3) {
            if (deleteRecord(records)) {
                modified = true;
            }
        } else if (choice == 4) {
            listAllRecords(records);
        } else {
            std::cout << "没有这个选项，请重新选择。\n";
        }
    }
}
