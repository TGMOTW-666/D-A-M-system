#ifndef DAM_DORMCHECK_H
#define DAM_DORMCHECK_H

#include <string>
#include <vector>

#include "storage.h"

// 查寝时间格式：YYYY-MM-DD HH:MM，且必须是真实存在的日期时间。
bool isValidCheckTime(const std::string& time);

// 一个学生在查寝时间点的状态
struct DormCheckEntry {
    std::string studentId;
    std::string name;
    std::string gender;
    std::string college;
    std::string building;
    std::string room;
    std::string status;   // 在寝 / 外出 / 无记录
    std::string lastTime; // 查寝时间点之前最后一条记录的时间，没有则为空
    std::string lastType; // 查寝时间点之前最后一条记录的类型（进/出），没有则为空
};

// 查寝汇总
struct DormCheckSummary {
    int total;    // 学生总数（按记录里出现过的学号去重）
    int inDorm;   // 该时间点在寝
    int outDorm;  // 该时间点外出
    int noRecord; // 该时间点之前没有任何记录

    DormCheckSummary() : total(0), inDorm(0), outDorm(0), noRecord(0) {}
};

// 按指定时间点还原每名学生的在寝状态。
// 规则：取该生“时间 <= checkTime”的最后一条记录，是“进”为在寝，是“出”为外出；
//       该时间点之前没有记录的学生状态为“无记录”。
// 所有在记录中出现过的学号都会出现在结果中；结果按寝室楼、寝室号、学号排序。
// checkTime 不合法时，结果为空。
void runDormCheck(const RecordList& records, const std::string& checkTime,
                  std::vector<DormCheckEntry>& entries);

// 统计在寝、外出、无记录人数
void summarizeDormCheck(const std::vector<DormCheckEntry>& entries,
                        DormCheckSummary& summary);

// 导出查寝结果（UTF-8 带 BOM、逗号分隔）：
// 先写查寝时间与学生总数等汇总行，空一行后写明细表
// （学号,姓名,性别,学院,寝室楼,寝室号,状态,最后记录时间,最后记录类型）。
// 成功返回 true，message 给出结果说明。
bool exportDormCheck(const std::string& path, const std::vector<DormCheckEntry>& entries,
                     const std::string& checkTime, const DormCheckSummary& summary,
                     std::string& message);

#endif // DAM_DORMCHECK_H
