#ifndef DAM_WARNING_H
#define DAM_WARNING_H

#include <string>
#include <vector>

#include "storage.h"

// 一条“疑似漏登记”：同一学生按时间排序后，相邻两条记录的进出类型相同
struct PairingIssue {
    std::string studentId;
    std::string name;
    std::string building;
    std::string room;
    std::string prevRecordId;
    std::string prevTime;
    std::string currRecordId;
    std::string currTime;
    std::string type; // 连续两次的类型：进/出
};

// 全表检查：按学号分组、组内按时间排序，相邻两条类型相同的都记一条
void findPairingIssues(const RecordList& records, std::vector<PairingIssue>& issues);

// 登记前检查：把新记录放进该学生的时间序列里，看前后相邻记录是否与它同类型。
// 有连续同类时返回 true，message 给出提示文字（可直接显示给用户）。
bool checkPairingBeforeRegister(const RecordList& records, const Record& newRec,
                                std::string& message);

// 晚归 / 未归预警条目
struct WarningItem {
    std::string kind; // 晚归 / 疑似未归
    std::string date;
    std::string studentId;
    std::string name;
    std::string building;
    std::string room;
    std::string time;   // 触发该条预警的记录时间
    std::string detail; // 判定依据
};

// 生成晚归、疑似未归名单，按“晚归在前、日期、学号”排序。
// 判定规则：
//   晚归     = 当天 22:30 及以后发生的“进”记录；
//   疑似未归 = 某学生某天只有“出”记录、当天没有“进”记录，
//              并且次日 06:00 前也没有“进”记录（06:00 整不算“前”）。
void findWarningList(const RecordList& records, std::vector<WarningItem>& items);

// 把预警名单导出为文本文件（UTF-8 带 BOM、逗号分隔，记事本/Excel 可直接打开）。
// 成功返回 true，message 给出结果说明。
bool exportWarningList(const std::string& path, const RecordList& records,
                       std::string& message);

// 特色功能菜单：进出配对校验、晚归/未归名单查看、预警名单导出
void featureMenu(const RecordList& records);

#endif // DAM_WARNING_H
