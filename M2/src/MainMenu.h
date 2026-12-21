#ifndef DAM_MAINMENU_H
#define DAM_MAINMENU_H

#include <string>

#include "storage.h"

// 运行主菜单循环。modified 表示内存中是否有尚未保存的修改。
void mainMenu(RecordList& records, std::string& dataPath, bool& modified);

#endif // DAM_MAINMENU_H
