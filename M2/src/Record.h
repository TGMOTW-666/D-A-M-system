#ifndef DAM_RECORD_H
#define DAM_RECORD_H

#include <string>

// 一条宿舍进出记录，字段与 data/records.csv 的 11 列一一对应
struct Record {
    std::string recordId;   // 记录编号，如 R0001
    std::string studentId;  // 学号
    std::string name;       // 姓名
    std::string gender;     // 性别：男/女
    std::string college;    // 学院
    std::string building;   // 寝室楼，如 7栋
    std::string room;       // 寝室号，如 401
    std::string type;       // 进出类型：进/出
    std::string time;       // 时间：YYYY-MM-DD HH:MM
    std::string reason;     // 事由，可为空
    std::string dutyPerson; // 值班人
};

#endif // DAM_RECORD_H
