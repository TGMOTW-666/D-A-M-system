#ifndef DAM_FILESTORAGE_H
#define DAM_FILESTORAGE_H

#include <string>

#include "Record.h"
#include "RecordList.h"

// 与《数据文件格式说明》v1.0 保持一致
extern const char* const kDataFilePath;
extern const char* const kDataFileHeader;

// 从 CSV 文件加载进出记录到 list。
// 每次加载都会先清空 list，再按文件行序尾插建表。
// 文件不存在或表头错误时返回 false，list 为空；其余情况返回 true。
// 成功/跳过的数据行数通过 okRows、badRows 带回；错误行写入当前目录 errors.log。
bool loadFromFile(const std::string& path, RecordList& list, int& okRows, int& badRows);

// 校验一条记录的字段，不检查编号是否重复。
// 不合法时返回 false，message 为“错误码 + 原因”；合法时 message 清空。
bool validateRecord(const Record& rec, std::string& message);

// 把链表按当前顺序保存为 CSV 文件（UTF-8 无 BOM、LF 换行）。
// 先写临时文件，成功后再替换目标文件；失败返回 false 且不破坏原文件。
bool saveToFile(const std::string& path, const RecordList& list);

#endif // DAM_FILESTORAGE_H
