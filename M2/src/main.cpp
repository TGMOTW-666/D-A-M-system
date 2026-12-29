// D-A-M-system 主程序入口（M3）
// 编译（仓库根目录）：
//   g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -I M2/src -I M3/src -DDAM_SEARCH_NO_MAIN M2/src/RecordList.cpp M2/src/FileStorage.cpp M2/src/DataSearch.cpp M2/src/RecordMenu.cpp M2/src/MainMenu.cpp M3/src/Warning.cpp M3/src/SortStats.cpp M3/src/DormCheck.cpp M3/src/DormCheckMenu.cpp M2/src/main.cpp -o build/DAM.exe

#include "MainMenu.h"
#include "storage.h"

#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

std::string trim(const std::string& s) {
    std::size_t begin = 0;
    while (begin < s.size() && (s[begin] == ' ' || s[begin] == '\t')) {
        ++begin;
    }
    std::size_t end = s.size();
    while (end > begin && (s[end - 1] == ' ' || s[end - 1] == '\t')) {
        --end;
    }
    return s.substr(begin, end - begin);
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    std::cout << "请输入数据文件路径（直接回车使用 " << kDataFilePath << "）：";
    std::string dataPath;
    if (!std::getline(std::cin, dataPath)) {
        return 0;
    }
    dataPath = trim(dataPath);
    if (dataPath.empty()) {
        dataPath = kDataFilePath;
    }

    RecordList records;
    int okRows = 0;
    int badRows = 0;
    if (loadFromFile(dataPath, records, okRows, badRows)) {
        std::cout << "加载完成：成功 " << okRows << " 行，跳过 " << badRows << " 行。\n";
        if (badRows > 0) {
            std::cout << "错误行已写入 errors.log，请检查数据文件。\n";
        }
    } else {
        std::cout << "无法加载数据文件：" << dataPath << "（文件不存在或表头错误）。\n";
        std::cout << "将以空记录进入系统，保存时会写入该路径。\n";
    }

    bool modified = false;
    mainMenu(records, dataPath, modified);
    return 0;
}
