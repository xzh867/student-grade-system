// main.cpp —— 程序入口
#include "ui.h"

int main() {
    setupConsole();          // 设置 UTF-8 控制台
    try {
        DataStore store;
        store.initialize();  // 加载数据；首次运行自动生成示例数据
        runApp(store);       // 登录 + 角色菜单
    } catch (const std::exception& e) {
        std::cout << "程序异常：" << e.what() << "\n";
        return 1;
    }
    return 0;
}
