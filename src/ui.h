// ui.h —— 控制台界面：登录循环 + 学生/教师/管理员三级菜单
#pragma once
#include "services.h"
#include "visual.h"

// 程序主入口：登录 → 按角色进入对应菜单 → 循环
void runApp(DataStore& store);
