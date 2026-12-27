// 排序与统计自测（M3）
// 编译（仓库根目录）：
//   g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp M3/src/Warning.cpp M3/src/SortStats.cpp M3/tests/sort_stats_test.cpp -o build/sort_stats_test.exe
// 运行：build\sort_stats_test.exe

#include "SortStats.h"
#include "Warning.h"

#include <iostream>
#include <set>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

int gPass = 0;
int gFail = 0;

void check(const std::string& name, bool ok) {
    if (ok) {
        ++gPass;
        std::cout << "[PASS] " << name << '\n';
    } else {
        ++gFail;
        std::cout << "[FAIL] " << name << '\n';
    }
}

Record makeRec(const std::string& id, const std::string& sid, const std::string& name,
               const std::string& type, const std::string& time,
               const std::string& building = "7栋", const std::string& room = "101") {
    Record r;
    r.recordId = id;
    r.studentId = sid;
    r.name = name;
    r.gender = "男";
    r.college = "计算机学院";
    r.building = building;
    r.room = room;
    r.type = type;
    r.time = time;
    r.reason = "";
    r.dutyPerson = "王慧";
    return r;
}

std::vector<std::string> listIds(const RecordList& list) {
    std::vector<std::string> ids;
    for (const RecordNode* cur = list.head; cur != nullptr; cur = cur->next) {
        ids.push_back(cur->data.recordId);
    }
    return ids;
}

std::vector<std::string> expected(const char* a, const char* b = nullptr,
                                  const char* c = nullptr, const char* d = nullptr) {
    std::vector<std::string> ids;
    ids.push_back(a);
    if (b != nullptr) ids.push_back(b);
    if (c != nullptr) ids.push_back(c);
    if (d != nullptr) ids.push_back(d);
    return ids;
}

bool timeAscending(const RecordList& list) {
    const RecordNode* prev = nullptr;
    for (const RecordNode* cur = list.head; cur != nullptr; cur = cur->next) {
        if (prev != nullptr && prev->data.time > cur->data.time) {
            return false;
        }
        prev = cur;
    }
    return true;
}

bool timeDescending(const RecordList& list) {
    const RecordNode* prev = nullptr;
    for (const RecordNode* cur = list.head; cur != nullptr; cur = cur->next) {
        if (prev != nullptr && prev->data.time < cur->data.time) {
            return false;
        }
        prev = cur;
    }
    return true;
}

bool studentAscending(const RecordList& list) {
    const RecordNode* prev = nullptr;
    for (const RecordNode* cur = list.head; cur != nullptr; cur = cur->next) {
        if (prev != nullptr && prev->data.studentId > cur->data.studentId) {
            return false;
        }
        prev = cur;
    }
    return true;
}

bool roomAscending(const RecordList& list) {
    const RecordNode* prev = nullptr;
    for (const RecordNode* cur = list.head; cur != nullptr; cur = cur->next) {
        if (prev != nullptr) {
            if (prev->data.building > cur->data.building) {
                return false;
            }
            if (prev->data.building == cur->data.building &&
                prev->data.room > cur->data.room) {
                return false;
            }
        }
        prev = cur;
    }
    return true;
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    // 1. 主链表排序：时间、学号、寝室号
    {
        RecordList list;
        addRecord(list, makeRec("R0001", "240002", "甲", "进", "2026-12-01 09:00", "7栋", "201"));
        addRecord(list, makeRec("R0002", "240001", "乙", "进", "2026-12-01 07:00", "8栋", "101"));
        addRecord(list, makeRec("R0003", "240002", "丙", "出", "2026-12-01 08:00", "7栋", "101"));

        sortRecords(list, SORT_BY_TIME, false);
        check("按时间升序排列节点", listIds(list) == expected("R0002", "R0003", "R0001"));
        check("时间升序尾指针正确", list.tail != nullptr && list.tail->data.recordId == "R0001");
        check("排序不改变节点数量", list.count == 3);

        sortRecords(list, SORT_BY_TIME, true);
        check("按时间降序排列节点", listIds(list) == expected("R0001", "R0003", "R0002"));
        check("时间降序头尾指针正确",
              list.head != nullptr && list.head->data.recordId == "R0001" &&
                  list.tail != nullptr && list.tail->data.recordId == "R0002");

        sortRecords(list, SORT_BY_STUDENT_ID, false);
        check("按学号升序排列节点", listIds(list) == expected("R0002", "R0001", "R0003"));

        sortRecords(list, SORT_BY_ROOM, false);
        check("按寝室楼、寝室号升序排列节点", listIds(list) == expected("R0003", "R0001", "R0002"));
    }

    // 2. 稳定排序：关键字相同的节点保持原有次序
    {
        RecordList timeList;
        addRecord(timeList, makeRec("R0101", "240001", "甲", "进", "2026-12-01 08:00"));
        addRecord(timeList, makeRec("R0102", "240001", "甲", "出", "2026-12-01 08:00"));
        addRecord(timeList, makeRec("R0103", "240001", "甲", "进", "2026-12-01 07:00"));
        sortRecords(timeList, SORT_BY_TIME, false);
        check("相同时间升序保持原次序", listIds(timeList) == expected("R0103", "R0101", "R0102"));
        sortRecords(timeList, SORT_BY_TIME, true);
        check("相同时间降序保持原次序", listIds(timeList) == expected("R0101", "R0102", "R0103"));

        RecordList studentList;
        addRecord(studentList, makeRec("R0201", "240002", "甲", "进", "2026-12-01 09:00"));
        addRecord(studentList, makeRec("R0202", "240001", "乙", "进", "2026-12-01 08:00"));
        addRecord(studentList, makeRec("R0203", "240002", "甲", "出", "2026-12-01 07:00"));
        sortRecords(studentList, SORT_BY_STUDENT_ID, false);
        check("相同学号保持原次序", listIds(studentList) == expected("R0202", "R0201", "R0203"));

        RecordList roomList;
        addRecord(roomList, makeRec("R0301", "240001", "甲", "进", "2026-12-01 08:00", "7栋", "101"));
        addRecord(roomList, makeRec("R0302", "240002", "乙", "进", "2026-12-01 08:00", "7栋", "101"));
        addRecord(roomList, makeRec("R0303", "240003", "丙", "进", "2026-12-01 08:00", "7栋", "102"));
        sortRecords(roomList, SORT_BY_ROOM, false);
        check("相同寝室保持原次序", listIds(roomList) == expected("R0301", "R0302", "R0303"));
    }

    // 3. 空链表、单节点排序
    {
        RecordList empty;
        sortRecords(empty, SORT_BY_TIME, false);
        check("空链表排序安全", empty.head == nullptr && empty.tail == nullptr && empty.count == 0);

        RecordList one;
        addRecord(one, makeRec("R0401", "240001", "甲", "进", "2026-12-01 08:00"));
        sortRecords(one, SORT_BY_TIME, true);
        check("单节点排序头尾一致",
              one.head != nullptr && one.tail == one.head && one.head->data.recordId == "R0401");
    }

    // 4. 排序结果保存后按新顺序回读
    {
        RecordList list;
        addRecord(list, makeRec("R0501", "240001", "甲", "进", "2026-12-01 08:00"));
        addRecord(list, makeRec("R0502", "240002", "乙", "进", "2026-12-01 07:00"));
        sortRecords(list, SORT_BY_TIME, true);
        check("排序结果保存成功", saveToFile("build/sort_stats_order.csv", list));

        RecordList loaded;
        int ok = 0;
        int bad = 0;
        bool result = loadFromFile("build/sort_stats_order.csv", loaded, ok, bad);
        check("排序结果回读成功", result && ok == 2 && bad == 0);
        check("保存时按链表新顺序写入",
              listIds(loaded) == expected("R0501", "R0502"));
    }

    // 5. 日期合法性
    {
        check("合法日期通过", isValidDateText("2026-12-01"));
        check("闰年 2 月 29 日通过", isValidDateText("2024-02-29"));
        check("平年 2 月 29 日拒绝", !isValidDateText("2026-02-29"));
        check("13 月拒绝", !isValidDateText("2026-13-01"));
        check("4 月 31 日拒绝", !isValidDateText("2026-04-31"));
        check("缺少前导 0 拒绝", !isValidDateText("2026-12-1"));
        check("非数字日期拒绝", !isValidDateText("abcd-12-01"));
    }

    // 6. 按日期统计
    {
        RecordList list;
        addRecord(list, makeRec("R0601", "240001", "甲", "进", "2026-12-01 08:00"));
        addRecord(list, makeRec("R0602", "240002", "乙", "出", "2026-12-01 09:00"));
        addRecord(list, makeRec("R0603", "240001", "甲", "进", "2026-12-01 18:00"));
        addRecord(list, makeRec("R0604", "240003", "丙", "出", "2026-12-02 10:00"));

        DailyStat stat;
        check("按日期统计返回 true", getDailyStat(list, "2026-12-01", stat));
        check("日期内进 2 人次、出 1 人次",
              stat.date == "2026-12-01" && stat.inCount == 2 && stat.outCount == 1);

        check("无记录日期仍扫描成功", getDailyStat(list, "2026-12-20", stat));
        check("无记录日期计数为 0", stat.inCount == 0 && stat.outCount == 0);
        check("非法日期统计返回 false", !getDailyStat(list, "2026-02-30", stat));
    }

    // 7. 按寝室和日期统计
    {
        RecordList list;
        addRecord(list, makeRec("R0701", "240001", "甲", "进", "2026-12-01 08:00", "7栋", "101"));
        addRecord(list, makeRec("R0702", "240002", "乙", "出", "2026-12-01 09:00", "7栋", "101"));
        addRecord(list, makeRec("R0703", "240003", "丙", "进", "2026-12-01 10:00", "7栋", "102"));
        addRecord(list, makeRec("R0704", "240004", "丁", "进", "2026-12-01 11:00", "8栋", "101"));
        addRecord(list, makeRec("R0705", "240001", "甲", "进", "2026-12-02 08:00", "7栋", "101"));

        DormDailyStat stat;
        check("按寝室和日期统计返回 true",
              getDormDailyStat(list, "7栋", "101", "2026-12-01", stat));
        check("只统计指定寝室和日期",
              stat.building == "7栋" && stat.room == "101" && stat.date == "2026-12-01" &&
                  stat.inCount == 1 && stat.outCount == 1);
        check("寝室日期无记录时计数为 0",
              getDormDailyStat(list, "7栋", "101", "2026-12-20", stat) &&
                  stat.inCount == 0 && stat.outCount == 0);
        check("非法日期寝室统计返回 false",
              !getDormDailyStat(list, "7栋", "101", "2026-02-30", stat));
    }

    // 8. 学生进出次数与在寝时长
    {
        RecordList list;
        addRecord(list, makeRec("R0801", "240001", "甲", "进", "2026-12-01 08:00", "7栋", "209"));
        addRecord(list, makeRec("R0802", "240001", "甲", "出", "2026-12-01 09:30", "7栋", "209"));
        addRecord(list, makeRec("R0803", "240001", "甲", "进", "2026-12-01 10:00", "7栋", "209"));
        addRecord(list, makeRec("R0804", "240002", "乙", "进", "2026-12-01 08:00", "7栋", "210"));

        StudentStayStat stat;
        check("学生统计返回 true", getStudentStayStat(list, "240001", stat));
        check("学生统计姓名寝室",
              stat.studentId == "240001" && stat.name == "甲" &&
                  stat.building == "7栋" && stat.room == "209");
        check("学生进出次数正确", stat.inCount == 2 && stat.outCount == 1);
        check("只配对相邻进-出", stat.pairCount == 1 && stat.pairs.size() == 1);
        check("在寝分钟数正确", stat.totalMinutes == 90);
        check("配对起止时间正确",
              !stat.pairs.empty() && stat.pairs[0].inTime == "2026-12-01 08:00" &&
                  stat.pairs[0].outTime == "2026-12-01 09:30");
        check("不存在的学生返回 false", !getStudentStayStat(list, "249999", stat));
        check("空学号返回 false", !getStudentStayStat(list, "", stat));
    }

    // 9. 乱序、跨天和连续同类型记录
    {
        RecordList list;
        addRecord(list, makeRec("R0901", "240001", "甲", "出", "2026-12-02 00:45"));
        addRecord(list, makeRec("R0902", "240001", "甲", "进", "2026-12-01 23:30"));
        StudentStayStat stat;
        getStudentStayStat(list, "240001", stat);
        check("乱序记录先按时间排序再配对",
              stat.pairCount == 1 && stat.totalMinutes == 75);
        check("跨天在寝时长显示正确", formatStayDuration(stat.totalMinutes) == "1 小时 15 分钟");

        RecordList repeated;
        addRecord(repeated, makeRec("R0911", "240002", "乙", "进", "2026-12-01 08:00"));
        addRecord(repeated, makeRec("R0912", "240002", "乙", "进", "2026-12-01 09:00"));
        addRecord(repeated, makeRec("R0913", "240002", "乙", "出", "2026-12-01 12:00"));
        getStudentStayStat(repeated, "240002", stat);
        check("连续同类型只统计有效的相邻配对",
              stat.inCount == 2 && stat.outCount == 1 && stat.pairCount == 1 &&
                  stat.totalMinutes == 180);

        RecordList sample;
        int sampleOk = 0;
        int sampleBad = 0;
        loadFromFile("data/records.csv", sample, sampleOk, sampleBad);
        StudentStayStat before;
        getStudentStayStat(sample, "250070", before);
        std::string firstId = sample.head != nullptr ? sample.head->data.recordId : "";
        std::string lastId = sample.tail != nullptr ? sample.tail->data.recordId : "";
        getStudentStayStat(sample, "250070", stat);
        bool orderKept = sample.head != nullptr && sample.tail != nullptr &&
                         sample.head->data.recordId == firstId &&
                         sample.tail->data.recordId == lastId;
        check("统计函数不改变链表顺序", orderKept);
        check("统计结果与链表顺序无关", before.totalMinutes == stat.totalMinutes);
    }

    // 10. 时长格式化边界
    {
        check("0 分钟显示", formatStayDuration(0) == "0 分钟");
        check("59 分钟显示", formatStayDuration(59) == "59 分钟");
        check("整小时显示", formatStayDuration(60) == "1 小时");
        check("小时分钟显示", formatStayDuration(61) == "1 小时 1 分钟");
        check("376 分钟显示", formatStayDuration(376) == "6 小时 16 分钟");
        check("负数按 0 处理", formatStayDuration(-5) == "0 分钟");
    }

    // 11. 样例数据核对
    {
        RecordList list;
        int ok = 0;
        int bad = 0;
        bool loaded = loadFromFile("data/records.csv", list, ok, bad);
        check("样例数据加载 1564 条", loaded && ok == 1564 && bad == 0);

        DailyStat daily;
        getDailyStat(list, "2026-12-10", daily);
        check("样例 2026-12-10 进 56、出 57",
              daily.inCount == 56 && daily.outCount == 57);

        DormDailyStat dorm;
        getDormDailyStat(list, "7栋", "209", "2026-12-01", dorm);
        check("样例 7栋209 在 2026-12-01 进 2、出 1",
              dorm.inCount == 2 && dorm.outCount == 1);
        getDormDailyStat(list, "7栋", "209", "2026-12-10", dorm);
        check("样例 7栋209 在 2026-12-10 无记录",
              dorm.inCount == 0 && dorm.outCount == 0);

        StudentStayStat student;
        getStudentStayStat(list, "250070", student);
        check("样例学生 250070 配对与时长",
              student.name == "金坚强" && student.inCount == 2 && student.outCount == 1 &&
                  student.pairCount == 1 && student.totalMinutes == 376);
        check("样例学生 250070 时长显示",
              formatStayDuration(student.totalMinutes) == "6 小时 16 分钟");

        std::vector<WarningItem> warnings;
        findWarningList(list, warnings);
        int late = 0;
        int unreturned = 0;
        std::set<std::string> lateIds;
        std::set<std::string> unreturnedIds;
        for (std::size_t i = 0; i < warnings.size(); ++i) {
            if (warnings[i].kind == "晚归") {
                ++late;
                lateIds.insert(warnings[i].studentId);
            } else {
                ++unreturned;
                unreturnedIds.insert(warnings[i].studentId);
            }
        }
        check("样例晚归 89 条且 89 人", late == 89 && lateIds.size() == 89);
        check("样例疑似未归 12 条", unreturned == 12 && unreturnedIds.size() == 12);
    }

    // 12. 排序样例数据后检查顺序
    {
        RecordList list;
        int ok = 0;
        int bad = 0;
        loadFromFile("data/records.csv", list, ok, bad);
        sortRecords(list, SORT_BY_STUDENT_ID, false);
        check("样例按学号升序整体有序", studentAscending(list) && list.count == 1564);
        sortRecords(list, SORT_BY_ROOM, false);
        check("样例按寝室号升序整体有序", roomAscending(list) && list.count == 1564);
        sortRecords(list, SORT_BY_TIME, true);
        check("样例按时间降序整体有序", timeDescending(list) && list.count == 1564);
        sortRecords(list, SORT_BY_TIME, false);
        check("样例按时间升序整体有序", timeAscending(list) && list.count == 1564);
        check("多次排序后头尾指针有效",
              list.head != nullptr && list.tail != nullptr && list.head->next != nullptr &&
                  list.tail->next == nullptr);
    }

    std::cout << "\n通过 " << gPass << " 项，失败 " << gFail << " 项\n";
    return gFail == 0 ? 0 : 1;
}
