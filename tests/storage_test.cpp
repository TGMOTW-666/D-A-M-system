// 数据存储模块自测程序（M2）
// 编译：g++ -std=c++17 -Wall -Wextra -I src src/RecordList.cpp src/FileStorage.cpp tests/storage_test.cpp -o build/storage_test.exe
// 运行：在仓库根目录执行 build/storage_test.exe

#include "storage.h"

#include <fstream>
#include <iostream>
#include <string>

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

void writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << content;
}

Record makeRecord() {
    Record r;
    r.studentId = "240001";
    r.name = "测试生";
    r.gender = "女";
    r.college = "计算机学院";
    r.building = "7栋";
    r.room = "401";
    r.type = "进";
    r.time = "2026-12-14 08:00";
    r.reason = "测试";
    r.dutyPerson = "王慧";
    return r;
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    // 1. 加载主样例
    {
        RecordList list;
        int ok = -1;
        int bad = -1;
        bool loaded = loadFromFile("data/records.csv", list, ok, bad);

        check("加载 data/records.csv 返回 true", loaded);
        check("成功 1564 行", ok == 1564);
        check("跳过 0 行", bad == 0);
        check("链表 count == 1564", list.count == 1564);
        check("头节点是 R0001", list.head != nullptr && list.head->data.recordId == "R0001");
        check("尾节点是 R1564", list.tail != nullptr && list.tail->data.recordId == "R1564");

        int n = 0;
        bool timeOrder = true;
        std::string prev;
        for (RecordNode* p = list.head; p != nullptr; p = p->next) {
            ++n;
            if (!prev.empty() && p->data.time < prev) {
                timeOrder = false;
            }
            prev = p->data.time;
        }
        check("遍历节点数 == 1564", n == 1564);
        check("记录按时间升序", timeOrder);
    }

    // 2. 保存后回读，内容要一致
    {
        RecordList list;
        int ok = 0;
        int bad = 0;
        loadFromFile("data/records.csv", list, ok, bad);

        check("saveToFile 返回 true", saveToFile("build/storage_roundtrip.csv", list));

        RecordList copy;
        int ok2 = 0;
        int bad2 = 0;
        bool loaded = loadFromFile("build/storage_roundtrip.csv", copy, ok2, bad2);

        check("回读成功 1564 行", loaded && ok2 == 1564 && bad2 == 0 && copy.count == 1564);

        bool same = true;
        RecordNode* a = list.head;
        RecordNode* b = copy.head;
        while (a != nullptr && b != nullptr) {
            if (a->data.recordId != b->data.recordId ||
                a->data.studentId != b->data.studentId ||
                a->data.name != b->data.name ||
                a->data.time != b->data.time ||
                a->data.reason != b->data.reason ||
                a->data.dutyPerson != b->data.dutyPerson) {
                same = false;
                break;
            }
            a = a->next;
            b = b->next;
        }
        check("回读内容与链表一致", same && a == nullptr && b == nullptr);
        check("重复保存到同一路径", saveToFile("build/storage_roundtrip.csv", list));
    }

    // 3. 空文件、只有表头、表头错误、文件不存在、带 BOM
    {
        writeFile("build/empty.csv", "");
        RecordList list;
        int ok = -1;
        int bad = -1;
        check("0 字节文件视为成功空集",
              loadFromFile("build/empty.csv", list, ok, bad) && ok == 0 && bad == 0 && list.count == 0);

        writeFile("build/header_only.csv", std::string(kDataFileHeader) + "\n");
        check("只有表头视为成功空集",
              loadFromFile("build/header_only.csv", list, ok, bad) && ok == 0 && bad == 0 && list.count == 0);

        writeFile("build/bad_header.csv", "编号,学号\nR0001,240001\n");
        check("表头不一致返回 false", !loadFromFile("build/bad_header.csv", list, ok, bad));

        check("文件不存在返回 false",
              !loadFromFile("build/does_not_exist.csv", list, ok, bad));

        std::string bomContent = "\xEF\xBB\xBF";
        bomContent += kDataFileHeader;
        bomContent += "\nR0001,240001,郑彦敏,女,计算机学院,7栋,401,进,2026-12-01 08:00,测试,王慧\n";
        writeFile("build/bom.csv", bomContent);
        check("带 UTF-8 BOM 的文件可加载",
              loadFromFile("build/bom.csv", list, ok, bad) && ok == 1 && bad == 0);
    }

    // 4. 错误样例文件 + errors.log
    {
        RecordList list;
        int ok = -1;
        int bad = -1;
        bool loaded = loadFromFile("tests/data/records_errors.csv", list, ok, bad);

        check("错误样例加载返回 true", loaded);
        check("错误样例成功 12 行", ok == 12);
        check("错误样例跳过 12 行", bad == 12);
        check("错误样例链表 count == 12", list.count == 12);

        std::ifstream in("errors.log", std::ios::binary);
        std::string line;
        std::string all;
        int lines = 0;
        while (std::getline(in, line)) {
            ++lines;
            all += line;
            all += '\n';
        }
        check("errors.log 写了 12 行", lines == 12);
        check("errors.log 含 E01", all.find("E01\t") != std::string::npos);
        check("errors.log 含 E02", all.find("E02\t") != std::string::npos);
        check("errors.log 含 E03", all.find("E03\t") != std::string::npos);
        check("errors.log 含 E04", all.find("E04\t") != std::string::npos);
        check("errors.log 含 E05", all.find("E05\t") != std::string::npos);
        check("errors.log 含 E06", all.find("E06\t") != std::string::npos);
        check("errors.log 含 E07", all.find("E07\t") != std::string::npos);
        check("errors.log 含 E08", all.find("E08\t") != std::string::npos);
    }

    // 4b. 表头错误时也要把 errors.log 覆盖为空，不能让上次的旧日志残留
    {
        RecordList list;
        int ok = 0;
        int bad = 0;
        loadFromFile("build/bad_header.csv", list, ok, bad);

        std::ifstream in("errors.log", std::ios::binary);
        std::string line;
        int lines = 0;
        while (std::getline(in, line)) {
            ++lines;
        }
        check("表头错误后 errors.log 为空", lines == 0);
    }

    // 5. 增、删、改、清空
    {
        RecordList list;
        int ok = 0;
        int bad = 0;
        loadFromFile("data/records.csv", list, ok, bad);

        Record rec = makeRecord();
        check("addRecord 自动编号成功", addRecord(list, rec));
        check("count 变为 1565", list.count == 1565);
        check("新记录编号为 R1565",
              list.tail != nullptr && list.tail->data.recordId == "R1565");
        check("findRecord 能查到 R1565", findRecord(list, "R1565") != nullptr);

        Record dup = makeRecord();
        dup.recordId = "R0001";
        check("重复编号 addRecord 失败", !addRecord(list, dup) && list.count == 1565);

        check("删除头节点 R0001", removeRecord(list, "R0001") && list.count == 1564);
        check("新头节点是 R0002",
              list.head != nullptr && list.head->data.recordId == "R0002");

        check("删除中间节点 R0500", removeRecord(list, "R0500") && list.count == 1563);
        check("删除尾节点 R1565", removeRecord(list, "R1565") && list.count == 1562);
        check("新尾节点是 R1564",
              list.tail != nullptr && list.tail->data.recordId == "R1564");
        check("删除不存在的编号返回 false",
              !removeRecord(list, "R9999") && list.count == 1562);

        Record modified = makeRecord();
        modified.reason = "修改后的事由";
        check("modifyRecord 修改 R0002", modifyRecord(list, "R0002", modified));
        Record* p = findRecord(list, "R0002");
        check("修改生效且编号不变",
              p != nullptr && p->reason == "修改后的事由" && p->recordId == "R0002");

        clearList(list);
        check("clearList 清空后 head/tail/count 归零",
              list.head == nullptr && list.tail == nullptr && list.count == 0);
    }

    // 6. 含逗号、双引号的字段保存后要能原样读回
    {
        RecordList list;
        int ok = 0;
        int bad = 0;
        loadFromFile("data/records.csv", list, ok, bad);

        Record* p = findRecord(list, "R0001");
        if (p != nullptr) {
            p->reason = "帮室友带饭,顺便取\"快递\"";
        }

        check("保存含引号的字段", saveToFile("build/storage_quote.csv", list));

        RecordList copy;
        int ok2 = 0;
        int bad2 = 0;
        loadFromFile("build/storage_quote.csv", copy, ok2, bad2);
        Record* q = findRecord(copy, "R0001");
        check("引号字段回读一致",
              q != nullptr && q->reason == "帮室友带饭,顺便取\"快递\"");
    }

    // 7. 保存到不存在的目录应失败
    {
        RecordList list;
        check("保存到不存在的目录返回 false",
              !saveToFile("build/no_such_dir/x.csv", list));
    }

    std::cout << "\n通过 " << gPass << " 项，失败 " << gFail << " 项\n";
    return gFail == 0 ? 0 : 1;
}
