#include "RecordList.h"

#include <iomanip>
#include <sstream>

RecordList::RecordList() : head(nullptr), tail(nullptr), count(0) {}

RecordList::~RecordList() {
    clearList(*this);
}

namespace {

// 记录编号格式：字母 R 加不少于 4 位数字
bool looksLikeRecordId(const std::string& id) {
    if (id.size() < 5 || id[0] != 'R') {
        return false;
    }
    for (std::size_t i = 1; i < id.size(); ++i) {
        if (id[i] < '0' || id[i] > '9') {
            return false;
        }
    }
    return true;
}

} // namespace

void clearList(RecordList& list) {
    RecordNode* cur = list.head;
    while (cur != nullptr) {
        RecordNode* next = cur->next;
        delete cur;
        cur = next;
    }
    list.head = nullptr;
    list.tail = nullptr;
    list.count = 0;
}

RecordNode* findRecordNode(RecordList& list, const std::string& recordId) {
    for (RecordNode* cur = list.head; cur != nullptr; cur = cur->next) {
        if (cur->data.recordId == recordId) {
            return cur;
        }
    }
    return nullptr;
}

Record* findRecord(RecordList& list, const std::string& recordId) {
    RecordNode* node = findRecordNode(list, recordId);
    return node != nullptr ? &node->data : nullptr;
}

bool addRecord(RecordList& list, const Record& rec) {
    Record data = rec;

    if (data.recordId.empty()) {
        // 调用方没有给编号，自动分配下一条
        data.recordId = nextRecordId(list);
    } else {
        if (!looksLikeRecordId(data.recordId)) {
            return false;
        }
        if (findRecordNode(list, data.recordId) != nullptr) {
            return false; // 编号已存在，不允许重复
        }
    }

    RecordNode* node = nullptr;
    try {
        node = new RecordNode(data);
    } catch (...) {
        return false; // 内存不足
    }

    if (list.tail != nullptr) {
        list.tail->next = node;
    } else {
        list.head = node;
    }
    list.tail = node;
    ++list.count;
    return true;
}

bool removeRecord(RecordList& list, const std::string& recordId) {
    RecordNode* prev = nullptr;
    RecordNode* cur = list.head;

    while (cur != nullptr && cur->data.recordId != recordId) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) {
        return false; // 没找到要删的记录
    }

    if (prev != nullptr) {
        prev->next = cur->next;
    } else {
        list.head = cur->next;
    }
    if (list.tail == cur) {
        list.tail = prev;
    }

    delete cur;
    --list.count;
    return true;
}

bool modifyRecord(RecordList& list, const std::string& recordId, const Record& rec) {
    RecordNode* node = findRecordNode(list, recordId);
    if (node == nullptr) {
        return false;
    }

    Record data = rec;
    data.recordId = recordId; // 编号是定位依据，不允许修改
    node->data = data;
    return true;
}

std::string nextRecordId(const RecordList& list) {
    long long maxNum = 0;
    bool found = false;

    for (RecordNode* cur = list.head; cur != nullptr; cur = cur->next) {
        const std::string& id = cur->data.recordId;
        if (id.size() < 5 || id[0] != 'R') {
            continue;
        }

        long long value = 0;
        bool valid = true;
        for (std::size_t i = 1; i < id.size(); ++i) {
            if (id[i] < '0' || id[i] > '9') {
                valid = false;
                break;
            }
            value = value * 10 + (id[i] - '0');
        }
        if (!valid) {
            continue;
        }

        if (!found || value > maxNum) {
            maxNum = value;
            found = true;
        }
    }

    long long next = found ? maxNum + 1 : 1;
    std::ostringstream os;
    os << 'R' << std::setw(4) << std::setfill('0') << next;
    return os.str();
}
