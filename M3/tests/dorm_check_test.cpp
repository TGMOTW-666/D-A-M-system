// 查寝点名自测（M3）：指定时间点在寝快照、汇总、导出
// 编译（仓库根目录）：
//   g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp M3/src/DormCheck.cpp M3/tests/dorm_check_test.cpp -o build/dorm_check_test.exe
// 运行：build\dorm_check_test.exe

#include "DormCheck.h"

#include <fstream>
#include <iostream>
#include <iterator>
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
               const std::string& room) {
    Record r;
    r.recordId = id;
    r.studentId = sid;
    r.name = name;
    r.gender = "男";
    r.college = "计算机学院";
    r.building = "7栋";
    r.room = room;
    r.type = type;
    r.time = time;
    r.reason = "";
    r.dutyPerson = "王慧";
    return r;
}

const DormCheckEntry* findEntry(const std::vector<DormCheckEntry>& entries,
                                const std::string& sid) {
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].studentId == sid) {
            return &entries[i];
        }
    }
    return NULL;
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    // 1. 时间格式校验
    check("时间 2026-12-01 23:00 合法", isValidCheckTime("2026-12-01 23:00"));
    check("闰年 2024-02-29 合法", isValidCheckTime("2024-02-29 00:00"));
    check("平年 2023-02-29 不合法", !isValidCheckTime("2023-02-29 00:00"));
    check("24:00 不合法", !isValidCheckTime("2026-12-01 24:00"));
    check("23:60 不合法", !isValidCheckTime("2026-12-01 23:60"));
    check("斜杠格式不合法", !isValidCheckTime("2026/12/01 23:00"));
    check("缺分钟不合法", !isValidCheckTime("2026-12-01"));
    check("单位数小时不合法", !isValidCheckTime("2026-12-01 8:00"));
    check("年份 0000 不合法", !isValidCheckTime("0000-01-01 00:00"));

    // 2. 构造 5 个小样本
    RecordList list;
    addRecord(list, makeRec("R0001", "240001", "甲", "出", "2026-12-01 08:00", "101"));
    addRecord(list, makeRec("R0002", "240001", "甲", "进", "2026-12-01 12:00", "101"));
    addRecord(list, makeRec("R0003", "240001", "甲", "出", "2026-12-01 13:00", "101"));
    addRecord(list, makeRec("R0004", "240001", "甲", "进", "2026-12-01 21:00", "101"));
    addRecord(list, makeRec("R0005", "240002", "乙", "出", "2026-12-01 09:00", "102"));
    addRecord(list, makeRec("R0006", "240002", "乙", "进", "2026-12-02 07:00", "102"));
    addRecord(list, makeRec("R0007", "240003", "丙", "进", "2026-12-03 08:00", "103"));
    addRecord(list, makeRec("R0008", "240004", "丁", "进", "2026-12-01 23:00", "104"));
    addRecord(list, makeRec("R0009", "240005", "戊", "出", "2026-12-01 22:59", "105"));

    // 3. 查寝时间 2026-12-01 23:00
    {
        std::vector<DormCheckEntry> entries;
        runDormCheck(list, "2026-12-01 23:00", entries);
        check("查寝结果 5 人", entries.size() == 5);

        const DormCheckEntry* a = findEntry(entries, "240001");
        const DormCheckEntry* b = findEntry(entries, "240002");
        const DormCheckEntry* c = findEntry(entries, "240003");
        const DormCheckEntry* d = findEntry(entries, "240004");
        const DormCheckEntry* e = findEntry(entries, "240005");

        check("甲最后一条进 21:00，判在寝",
              a != NULL && a->status == "在寝" && a->lastTime == "2026-12-01 21:00");
        check("乙最后一条出 09:00，判外出",
              b != NULL && b->status == "外出" && b->lastTime == "2026-12-01 09:00");
        check("丙只有之后才到的记录，判无记录",
              c != NULL && c->status == "无记录" && c->lastTime.empty() &&
                  c->lastType.empty() && c->name == "丙");
        check("丁 23:00 整的进记录算在查寝时刻之前", d != NULL && d->status == "在寝");
        check("戊 22:59 的出记录判外出", e != NULL && e->status == "外出");

        DormCheckSummary summary;
        summarizeDormCheck(entries, summary);
        check("汇总：总 5、在寝 2、外出 2、无记录 1",
              summary.total == 5 && summary.inDorm == 2 && summary.outDorm == 2 &&
                  summary.noRecord == 1);

        check("结果按寝室号排序，101 在前、105 在后",
              entries.size() == 5 && entries.front().studentId == "240001" &&
                  entries.back().studentId == "240005");

        // 导出
        std::string message;
        check("导出查寝结果返回 true",
              exportDormCheck("build/dorm_check_test.txt", entries, "2026-12-01 23:00",
                              summary, message));
        check("导出提示包含已导出", message.find("已导出") != std::string::npos);

        std::ifstream in("build/dorm_check_test.txt", std::ios::binary);
        std::string content((std::istreambuf_iterator<char>(in)),
                            std::istreambuf_iterator<char>());
        check("导出文件带 UTF-8 BOM",
              content.size() >= 3 && static_cast<unsigned char>(content[0]) == 0xEF &&
                  static_cast<unsigned char>(content[1]) == 0xBB &&
                  static_cast<unsigned char>(content[2]) == 0xBF);
        check("导出文件含查寝时间",
              content.find("查寝时间,2026-12-01 23:00") != std::string::npos);
        check("导出文件含汇总",
              content.find("学生总数,5") != std::string::npos &&
                  content.find("在寝,2") != std::string::npos &&
                  content.find("外出,2") != std::string::npos &&
                  content.find("无记录,1") != std::string::npos);
        check("导出文件含明细表头",
              content.find("学号,姓名,性别,学院,寝室楼,寝室号,状态,最后记录时间,最后记录类型") !=
                  std::string::npos);
        check("导出文件含无记录学生", content.find("240003") != std::string::npos);
    }

    // 4. 查寝时间 2026-12-02 07:00（乙已回来；丙仍无记录）
    {
        std::vector<DormCheckEntry> entries;
        runDormCheck(list, "2026-12-02 07:00", entries);
        DormCheckSummary summary;
        summarizeDormCheck(entries, summary);
        const DormCheckEntry* b = findEntry(entries, "240002");
        check("乙 12-02 07:00 的进记录算在查寝时刻之前",
              b != NULL && b->status == "在寝" && b->lastTime == "2026-12-02 07:00");
        check("总 5、在寝 3、外出 1、无记录 1",
              summary.total == 5 && summary.inDorm == 3 && summary.outDorm == 1 &&
                  summary.noRecord == 1);
    }

    // 5. 查寝时间很早：全部无记录
    {
        std::vector<DormCheckEntry> entries;
        runDormCheck(list, "2026-12-01 07:00", entries);
        DormCheckSummary summary;
        summarizeDormCheck(entries, summary);
        check("早于所有记录时全部无记录",
              summary.total == 5 && summary.inDorm == 0 && summary.outDorm == 0 &&
                  summary.noRecord == 5);
    }

    // 6. 非法时间返回空结果；空链表
    {
        std::vector<DormCheckEntry> entries;
        runDormCheck(list, "2026-13-01 07:00", entries);
        check("非法查寝时间返回空结果", entries.empty());

        RecordList empty;
        std::vector<DormCheckEntry> emptyEntries;
        runDormCheck(empty, "2026-12-01 23:00", emptyEntries);
        DormCheckSummary summary;
        summarizeDormCheck(emptyEntries, summary);
        check("空链表查寝结果为空、汇总为 0",
              emptyEntries.empty() && summary.total == 0 && summary.inDorm == 0 &&
                  summary.outDorm == 0 && summary.noRecord == 0);

        std::string message;
        check("空结果也能导出",
              exportDormCheck("build/dorm_check_empty.txt", emptyEntries, "2026-12-01 23:00",
                              summary, message));
    }

    // 7. 样例数据核对
    {
        RecordList data;
        int ok = 0;
        int bad = 0;
        bool loaded = loadFromFile("data/records.csv", data, ok, bad);
        check("加载样例数据 1564 条", loaded && ok == 1564 && bad == 0);

        std::vector<DormCheckEntry> entries;
        DormCheckSummary summary;

        runDormCheck(data, "2026-12-13 23:59", entries);
        summarizeDormCheck(entries, summary);
        check("样例 12-13 23:59：总 600、在寝 295、外出 305、无记录 0",
              summary.total == 600 && summary.inDorm == 295 && summary.outDorm == 305 &&
                  summary.noRecord == 0);
        const DormCheckEntry* jin = findEntry(entries, "250070");
        check("样例 250070 金坚强该时刻在寝",
              jin != NULL && jin->name == "金坚强" && jin->status == "在寝");

        runDormCheck(data, "2026-12-06 23:00", entries);
        summarizeDormCheck(entries, summary);
        check("样例 12-06 23:00：总 600、在寝 131、外出 146、无记录 323",
              summary.total == 600 && summary.inDorm == 131 && summary.outDorm == 146 &&
                  summary.noRecord == 323);
    }

    std::cout << "\n通过 " << gPass << " 项，失败 " << gFail << " 项\n";
    return gFail == 0 ? 0 : 1;
}
