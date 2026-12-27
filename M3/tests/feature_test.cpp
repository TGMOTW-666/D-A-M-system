// 特色功能自测（M3）：配对校验、晚归/未归预警、预警导出
// 编译（仓库根目录）：
//   g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -I M2/src -I M3/src M2/src/RecordList.cpp M2/src/FileStorage.cpp M3/src/Warning.cpp M3/tests/feature_test.cpp -o build/feature_test.exe
// 运行：build\feature_test.exe

#include "Warning.h"

#include <fstream>
#include <iostream>
#include <iterator>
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
               const std::string& room = "101") {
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

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    // 1. 登记前的“疑似漏登记”检查
    {
        RecordList list;
        addRecord(list, makeRec("R0001", "240001", "甲", "进", "2026-12-01 08:00"));
        addRecord(list, makeRec("R0002", "240001", "甲", "出", "2026-12-01 12:00"));
        addRecord(list, makeRec("R0003", "240002", "乙", "出", "2026-12-01 09:00"));
        addRecord(list, makeRec("R0004", "240002", "乙", "进", "2026-12-01 18:00"));

        std::string msg;
        Record r = makeRec("R9001", "240001", "甲", "进", "2026-12-01 17:00");
        check("登记前：上一条为出、新登记进，不警告", !checkPairingBeforeRegister(list, r, msg));

        r = makeRec("R9002", "240001", "甲", "出", "2026-12-01 17:00");
        check("登记前：上一条也是出，警告",
              checkPairingBeforeRegister(list, r, msg) &&
                  msg.find("疑似漏登记") != std::string::npos);

        r = makeRec("R9003", "240001", "甲", "进", "2026-12-01 07:00");
        check("登记前：插入最早、下一条同为进，警告",
              checkPairingBeforeRegister(list, r, msg));

        r = makeRec("R9004", "240001", "甲", "出", "2026-12-01 07:00");
        check("登记前：插入最早、下一条为进，新出，不警告",
              !checkPairingBeforeRegister(list, r, msg));

        r = makeRec("R9005", "240002", "乙", "进", "2026-12-01 19:00");
        check("登记前：该生上一条是进，新进警告",
              checkPairingBeforeRegister(list, r, msg));

        r = makeRec("R9006", "240003", "丙", "进", "2026-12-01 08:00");
        check("登记前：别的学号不参与比较", !checkPairingBeforeRegister(list, r, msg));

        RecordList empty;
        r = makeRec("R9007", "240009", "丁", "进", "2026-12-01 08:00");
        check("登记前：空链表不警告", !checkPairingBeforeRegister(empty, r, msg));
    }

    // 2. 全表配对异常检查
    {
        RecordList list;
        addRecord(list, makeRec("R0005", "240003", "丙", "出", "2026-12-01 08:00"));
        addRecord(list, makeRec("R0006", "240003", "丙", "出", "2026-12-01 10:00"));
        addRecord(list, makeRec("R0007", "240003", "丙", "进", "2026-12-01 12:00"));
        addRecord(list, makeRec("R0008", "240004", "丁", "进", "2026-12-01 08:00"));
        addRecord(list, makeRec("R0009", "240004", "丁", "出", "2026-12-01 10:00"));
        addRecord(list, makeRec("R0010", "240004", "丁", "进", "2026-12-01 12:00"));
        addRecord(list, makeRec("R0011", "240004", "丁", "出", "2026-12-01 14:00"));
        addRecord(list, makeRec("R0012", "240005", "戊", "进", "2026-12-01 07:00"));
        addRecord(list, makeRec("R0013", "240005", "戊", "进", "2026-12-01 09:00"));

        std::vector<PairingIssue> issues;
        findPairingIssues(list, issues);
        check("配对异常共 2 处", issues.size() == 2);
        check("异常学生为 240003、240005",
              issues.size() == 2 && issues[0].studentId == "240003" &&
                  issues[1].studentId == "240005");
        check("第一条异常类型为出", !issues.empty() && issues[0].type == "出");

        RecordList empty;
        std::vector<PairingIssue> emptyIssues;
        findPairingIssues(empty, emptyIssues);
        check("空链表无配对异常", emptyIssues.empty());
    }

    // 3. 晚归 / 未归判定（含边界）
    {
        RecordList list;
        // 正常成对
        addRecord(list, makeRec("R0101", "240011", "甲", "出", "2026-12-01 08:00"));
        addRecord(list, makeRec("R0102", "240011", "甲", "进", "2026-12-01 18:00"));
        // 22:45 进：晚归
        addRecord(list, makeRec("R0103", "240012", "乙", "进", "2026-12-01 22:45"));
        // 22:29 进：不算晚归
        addRecord(list, makeRec("R0104", "240013", "丙", "进", "2026-12-01 22:29"));
        // 22:30 进：算晚归（边界）
        addRecord(list, makeRec("R0105", "240014", "丁", "进", "2026-12-01 22:30"));
        // 当天只有出：未归
        addRecord(list, makeRec("R0106", "240015", "戊", "出", "2026-12-01 09:00"));
        // 次日 05:30 进：不算未归
        addRecord(list, makeRec("R0107", "240016", "己", "出", "2026-12-01 09:00"));
        addRecord(list, makeRec("R0108", "240016", "己", "进", "2026-12-02 05:30"));
        // 次日 06:00 进：算未归（06:00 不是“06:00 前”）
        addRecord(list, makeRec("R0109", "240017", "庚", "出", "2026-12-01 09:00"));
        addRecord(list, makeRec("R0110", "240017", "庚", "进", "2026-12-02 06:00"));
        // 当天有进：不算未归
        addRecord(list, makeRec("R0111", "240018", "辛", "出", "2026-12-01 09:00"));
        addRecord(list, makeRec("R0112", "240018", "辛", "进", "2026-12-01 21:00"));

        std::vector<WarningItem> items;
        findWarningList(list, items);

        int late = 0;
        int unreturned = 0;
        std::set<std::string> lateIds;
        std::set<std::string> unreturnedIds;
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (items[i].kind == "晚归") {
                ++late;
                lateIds.insert(items[i].studentId);
            } else if (items[i].kind == "疑似未归") {
                ++unreturned;
                unreturnedIds.insert(items[i].studentId);
            }
        }
        check("晚归 2 条（22:30 含边界，22:29 不算）",
              late == 2 && lateIds.count("240012") > 0 && lateIds.count("240014") > 0);
        check("未归 2 条（240015 当天只有出、240017 次日 06:00 才进）",
              unreturned == 2 && unreturnedIds.count("240015") > 0 &&
                  unreturnedIds.count("240017") > 0);
        check("次日 05:30 进楼不算未归", unreturnedIds.count("240016") == 0);
        check("当天有进记录不算未归", unreturnedIds.count("240018") == 0);
        check("预警总数 4 条", items.size() == 4);

        // 导出
        std::string message;
        check("导出预警名单返回 true",
              exportWarningList("build/warning_test.txt", list, message));

        std::ifstream in("build/warning_test.txt", std::ios::binary);
        std::string content((std::istreambuf_iterator<char>(in)),
                            std::istreambuf_iterator<char>());
        check("导出文件带 UTF-8 BOM",
              content.size() >= 3 && static_cast<unsigned char>(content[0]) == 0xEF &&
                  static_cast<unsigned char>(content[1]) == 0xBB &&
                  static_cast<unsigned char>(content[2]) == 0xBF);
        check("导出文件含表头", content.find("类型,日期,学号") != std::string::npos);
        check("导出文件含晚归学生", content.find("240012") != std::string::npos);
        check("导出文件含未归学生", content.find("240015") != std::string::npos);

        // 空链表的预警
        RecordList empty;
        std::vector<WarningItem> emptyItems;
        findWarningList(empty, emptyItems);
        check("空链表无预警", emptyItems.empty());
    }

    // 4. 用仓库样例数据核对结果
    {
        RecordList list;
        int ok = 0;
        int bad = 0;
        bool loaded = loadFromFile("data/records.csv", list, ok, bad);
        check("加载样例数据 1564 条", loaded && ok == 1564 && bad == 0);

        std::vector<WarningItem> items;
        findWarningList(list, items);
        int late = 0;
        int unreturned = 0;
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (items[i].kind == "晚归") {
                ++late;
            } else {
                ++unreturned;
            }
        }
        check("样例数据晚归 89 条", late == 89);
        check("样例数据疑似未归 12 条", unreturned == 12);

        std::vector<PairingIssue> issues;
        findPairingIssues(list, issues);
        check("样例数据配对异常 34 处", issues.size() == 34);

        std::string message;
        check("样例数据导出成功",
              exportWarningList("build/warning_real.txt", list, message));
    }

    std::cout << "\n通过 " << gPass << " 项，失败 " << gFail << " 项\n";
    return gFail == 0 ? 0 : 1;
}
