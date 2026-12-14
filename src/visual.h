// visual.h —— 控制台数据可视化：成绩分布饼图、分数段柱状图
#pragma once
#include "services.h"

class Visualizer {
public:
    // 饼图：data 为 (标签, 数量)
    static void pie(const string& title, const vector<pair<string, int>>& data);
    // 横向柱状图：data 为 (标签, 数量)
    static void bar(const string& title, const vector<pair<string, int>>& data);
};
