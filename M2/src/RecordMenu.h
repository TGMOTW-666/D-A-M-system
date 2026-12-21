#ifndef DAM_RECORDMENU_H
#define DAM_RECORDMENU_H

#include "storage.h"

// 记录管理菜单：登记、修改、删除、查看全部。
// 有数据改动时会把 modified 置为 true。
void recordManageMenu(RecordList& records, bool& modified);

#endif // DAM_RECORDMENU_H
