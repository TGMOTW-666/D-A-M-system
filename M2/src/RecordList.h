#ifndef DAM_RECORDLIST_H
#define DAM_RECORDLIST_H

#include <string>

#include "Record.h"

// 单链表节点：一条记录 + 指向下一条记录的指针
struct RecordNode {
    Record data;
    RecordNode* next;

    explicit RecordNode(const Record& rec) : data(rec), next(nullptr) {}
};

// 单链表本体：头指针、尾指针、节点数。尾插法插入为 O(1)。
// 注意：本类型禁止拷贝，避免两个 RecordList 指向同一批节点导致重复释放。
struct RecordList {
    RecordNode* head;
    RecordNode* tail;
    int count;

    RecordList();
    ~RecordList();

    RecordList(const RecordList&) = delete;
    RecordList& operator=(const RecordList&) = delete;
};

// 释放链表中全部节点，头尾指针置空，count 归零
void clearList(RecordList& list);

// 按记录编号顺序查找，返回节点指针；找不到返回 nullptr
RecordNode* findRecordNode(RecordList& list, const std::string& recordId);

// 按记录编号查找，返回记录内容的指针；找不到返回 nullptr
Record* findRecord(RecordList& list, const std::string& recordId);

// 尾插一条记录。recordId 为空时按“当前最大编号 + 1”自动生成；
// 指定了编号时要求格式合法且不与已有记录重复。成功返回 true。
bool addRecord(RecordList& list, const Record& rec);

// 按记录编号删除节点，删除后链表不断链。成功返回 true
bool removeRecord(RecordList& list, const std::string& recordId);

// 按记录编号修改记录内容（编号本身不允许修改）。成功返回 true
bool modifyRecord(RecordList& list, const std::string& recordId, const Record& rec);

// 计算下一条记录编号：R0001、R0002……，超过 R9999 后自然增长为 R10000
std::string nextRecordId(const RecordList& list);

// 主链表的排序字段
enum SortField {
    SORT_BY_TIME,       // 进出时间
    SORT_BY_STUDENT_ID, // 学号
    SORT_BY_ROOM        // 先比寝室楼，再比寝室号
};

// 稳定排序主链表，只调整节点顺序，不改变节点内容和数量
void sortRecords(RecordList& list, SortField field, bool descending = false);

#endif // DAM_RECORDLIST_H
